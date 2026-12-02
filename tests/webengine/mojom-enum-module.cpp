#include <algorithm>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#ifndef __FILC__
#error Build this test with Fil-C.
#endif

namespace {

void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

std::string readFile(const char *path)
{
    std::ifstream file(path, std::ios::binary);
    require(bool(file), "Cannot read Mojom source or compiled module");
    return {std::istreambuf_iterator<char>(file), {}};
}

using Reference = size_t;
enum class Type { None, Boolean, Number, Text, Global, Tuple, List, Map, OrderedMap, Object };

struct Node {
    Type type;
    std::string text;
    int32_t number = 0;
    std::vector<Reference> items;
    std::map<std::string, Reference, std::less<>> properties;
};

class ModuleReader {
public:
    explicit ModuleReader(std::string_view bytes) : bytes_(bytes) {}

    Reference read()
    {
        require(byte() == 0x80 && byte() == 2, "Expected pickle protocol 2");
        while (true) {
            switch (byte()) {
            case 'N': push(Type::None); break;
            case 0x88: push(Type::Boolean, {}, 1); break;
            case 0x89: push(Type::Boolean); break;
            case 'J': push(Type::Number, {}, std::bit_cast<int32_t>(word())); break;
            case 'X': push(Type::Text, take(word())); break;
            case ')': push(Type::Tuple); break;
            case ']': push(Type::List); break;
            case '}': push(Type::Map); break;
            case 'c': {
                const auto package = line();
                push(Type::Global, package + '.' + line());
                break;
            }
            case 0x81:
                require(at(pop()).type == Type::Tuple, "NEWOBJ expects an empty tuple");
                push(Type::Object, at(pop()).text);
                break;
            case 'R':
                require(at(pop()).type == Type::Tuple &&
                        at(pop()).text == "collections.OrderedDict", "Unexpected pickle constructor");
                push(Type::OrderedMap);
                break;
            case 'r':
                require(memo_.emplace(word(), top()).second, "Duplicate pickle memo entry");
                break;
            case 'j': stack_.push_back(memo_.at(word())); break;
            case 'b': {
                const auto state = pop();
                require(at(top()).type == Type::Object && at(state).type == Type::Map,
                        "BUILD expects an object and state");
                nodes_[top()].properties = at(state).properties;
                break;
            }
            case 'a': {
                const auto item = pop();
                require(at(top()).type == Type::List, "APPEND expects a list");
                nodes_[top()].items.push_back(item);
                break;
            }
            case 's': {
                const auto value = pop();
                const auto key = pop();
                require(at(key).type == Type::Text && at(top()).type == Type::Map,
                        "SETITEM expects a dictionary with text keys");
                require(nodes_[top()].properties.emplace(at(key).text, value).second,
                        "Duplicate pickle dictionary entry");
                break;
            }
            case '.':
                require(stack_.size() == 1 && cursor_ == bytes_.size(), "Incomplete pickle root");
                return top();
            default:
                throw std::runtime_error("Unexpected opcode in the Mojom module");
            }
        }
    }

    const Node &at(Reference reference) const { return nodes_.at(reference); }

    Reference property(Reference reference, std::string_view key) const
    {
        const auto &entries = at(reference).properties;
        const auto found = entries.find(key);
        require(found != entries.end(), "Missing Mojom module property");
        return found->second;
    }

    const Node &value(Reference reference, std::string_view key) const
    {
        return at(property(reference, key));
    }

private:
    std::string take(size_t length)
    {
        require(length <= bytes_.size() - cursor_, "Truncated Mojom module");
        const auto result = bytes_.substr(cursor_, length);
        cursor_ += length;
        return std::string(result);
    }

    unsigned char byte()
    {
        require(cursor_ < bytes_.size(), "Truncated Mojom opcode");
        return static_cast<unsigned char>(bytes_[cursor_++]);
    }

    uint32_t word()
    {
        uint32_t result = 0;
        for (unsigned shift = 0; shift < 32; shift += 8)
            result |= uint32_t(byte()) << shift;
        return result;
    }

    std::string line()
    {
        const auto end = bytes_.find('\n', cursor_);
        require(end != bytes_.npos, "Truncated pickle global name");
        auto result = take(end - cursor_);
        ++cursor_;
        return result;
    }

    void push(Type type, std::string text = {}, int32_t number = 0)
    {
        stack_.push_back(nodes_.size());
        nodes_.push_back({type, std::move(text), number, {}, {}});
    }

    Reference top() const
    {
        require(!stack_.empty(), "Mojom pickle stack underflow");
        return stack_.back();
    }

    Reference pop()
    {
        const auto result = top();
        stack_.pop_back();
        return result;
    }

    const std::string_view bytes_;
    size_t cursor_ = 0;
    std::vector<Node> nodes_;
    std::vector<Reference> stack_;
    std::map<uint32_t, Reference> memo_;
};

using Attribute = std::variant<bool, int32_t, std::string>;
using Attributes = std::map<std::string, Attribute, std::less<>>;

struct Field {
    std::string name;
    std::optional<std::string> initializer;
    std::optional<std::string> alias;
    int32_t value;
    Attributes attributes;
};

struct Enum {
    std::string name;
    std::vector<Field> fields;
    Attributes attributes;
};

Attributes readAttributes(const std::string &body)
{
    Attributes result;
    std::istringstream input(body);
    for (std::string entry; std::getline(input, entry, ',');) {
        std::erase_if(entry, [](char character) {
            return std::string_view(" \t\r").contains(character);
        });
        const auto equal = entry.find('=');
        const auto name = entry.substr(0, equal);
        Attribute value = true;
        if (equal != entry.npos) {
            const auto token = entry.substr(equal + 1);
            if (token.starts_with('"') && token.ends_with('"') && token.size() >= 2)
                value = token.substr(1, token.size() - 2);
            else
                value = static_cast<int32_t>(std::stoll(token, nullptr, 0));
        }
        require(!name.empty() && result.emplace(name, value).second, "Invalid source attribute list");
    }
    return result;
}

std::pair<std::string, std::vector<Enum>> readSource(const char *path)
{
    std::ifstream source(path);
    require(bool(source), "Cannot read the pinned Mojom file");
    const std::regex module(R"(^\s*module\s+(\w+(\.\w+)*)\s*;\s*$)");
    const std::regex attributes(R"(^\s*\[([^\]]+)\]\s*$)");
    const std::regex declaration(R"(^\s*enum\s+(\w+)\s*\{\s*$)");
    const std::regex field(R"(^\s*(?:\[([^\]]+)\]\s*)?(\w+)(?:\s*=\s*(?:(-?(?:0[xX][0-9a-fA-F]+|[0-9]+))|([a-zA-Z_]\w*)))?\s*,?\s*$)");
    std::string module_name;
    std::vector<Enum> enums;
    Attributes pending_attributes;
    bool inside_enum = false;
    for (std::string line; std::getline(source, line);) {
        if (const auto start = line.find("//"); start != line.npos)
            line.resize(start);
        if (line.find_first_not_of(" \t\r") == line.npos)
            continue;
        std::smatch match;
        if (!inside_enum && std::regex_match(line, match, module)) {
            module_name = match[1];
        } else if (!inside_enum && std::regex_match(line, match, attributes)) {
            pending_attributes = readAttributes(match[1].str());
        } else if (!inside_enum && std::regex_match(line, match, declaration)) {
            enums.push_back({match[1].str(), {}, std::exchange(pending_attributes, {})});
            inside_enum = true;
        } else if (inside_enum && std::regex_match(line, match, field)) {
            auto &fields = enums.back().fields;
            Field entry{match[2].str(), {}, {}, 0, readAttributes(match[1].str())};
            if (match[3].matched) {
                entry.initializer = match[3].str();
                entry.value = static_cast<int32_t>(std::stoll(*entry.initializer, nullptr, 0));
            } else if (match[4].matched) {
                entry.alias = match[4].str();
                const auto target = std::ranges::find(fields, *entry.alias, &Field::name);
                require(target != fields.end(), "Expected an earlier field for a Mojom alias");
                entry.value = target->value;
            } else if (!fields.empty()) {
                entry.value = fields.back().value + int64_t{1};
            }
            fields.push_back(std::move(entry));
        } else if (inside_enum && line.find("};") != line.npos) {
            inside_enum = false;
        } else {
            throw std::runtime_error("Unexpected line in Mojom enum test source: " + line);
        }
    }
    require(!module_name.empty() && !enums.empty() && !inside_enum && pending_attributes.empty(),
            "Missing test source declarations");
    return {std::move(module_name), std::move(enums)};
}

void verifyAttributes(const ModuleReader &reader, Reference attribute_map, const Attributes &expected)
{
    const auto &map = reader.at(attribute_map);
    if (expected.empty()) {
        require(map.type == Type::None, "An unannotated declaration must have no attributes");
        return;
    }
    require(map.type == Type::Map && map.properties.size() == expected.size(),
            "The emitted attribute list must match the source");
    for (const auto &[name, value] : expected) {
        const auto &actual = reader.value(attribute_map, name);
        bool matches = false;
        if (const auto *number = std::get_if<int32_t>(&value))
            matches = actual.type == Type::Number && actual.number == *number;
        else if (const auto *text = std::get_if<std::string>(&value))
            matches = actual.type == Type::Text && actual.text == *text;
        else
            matches = actual.type == Type::Boolean && actual.number == std::get<bool>(value);
        require(matches, "The emitted enum attribute must preserve its type and value");
    }
}

void verify(const ModuleReader &reader, Reference module, std::string_view path,
            std::string_view metadata, const std::string &module_name,
            const std::vector<Enum> &expected)
{
    require(reader.at(module).text == "mojom.generate.module.Module" &&
            reader.value(module, "path").text == path &&
            reader.value(module, "mojom_namespace").text == module_name &&
            reader.value(module, "namespace").type == Type::None &&
            reader.value(module, "attributes").type == Type::None,
            "Mojom module identity and namespace");
    const auto meta = reader.property(module, "metadata");
    const bool matches_metadata = metadata.empty() ? reader.at(meta).properties.empty()
            : reader.value(meta, "webui_module_path").text == metadata;
    require(matches_metadata &&
            reader.value(module, "imported_kinds").type == Type::OrderedMap,
            "Mojom metadata and imported kind map");
    for (const auto *key : {"structs", "unions", "interfaces", "features", "constants", "imports"})
        require(reader.value(module, key).type == Type::List && reader.value(module, key).items.empty(),
                "An enum module must have no non-enum declarations");
    const auto &enums = reader.value(module, "enums").items;
    const auto kinds = reader.property(module, "kinds");
    const auto values = reader.property(module, "values");
    require(enums.size() == expected.size() && reader.at(kinds).properties.size() == 36 + enums.size(),
            "Mojom enums and primitive kinds");
    for (const auto *key : {"b", "?i32", "h:d:p", "?s"}) {
        const auto primitive = reader.property(kinds, key);
        require(reader.value(primitive, "spec").text == key &&
                reader.value(primitive, "is_nullable").number == (key[0] == '?'),
                "Mojom primitive kind identity and nullability");
    }
    size_t field_count = 0;
    for (size_t index = 0; index < enums.size(); ++index) {
        const auto id = enums[index];
        const auto &definition = expected[index];
        const auto spec = "x:" + module_name + '.' + definition.name;
        const auto shared = reader.property(id, "shared_definition");
        require(reader.at(id).text == "mojom.generate.module.Enum" &&
                reader.property(id, "module") == module && reader.property(kinds, spec) == id &&
                reader.value(id, "spec").text == spec && reader.value(shared, "mojom_name").text == definition.name,
                "Enum kinds must refer back to their module and share identity");
        verifyAttributes(reader, reader.property(shared, "attributes"), definition.attributes);
        const auto &fields = reader.value(shared, "fields").items;
        require(fields.size() == definition.fields.size(), "Mojom field count");
        field_count += fields.size();
        if (!fields.empty()) {
            const auto range = std::ranges::minmax_element(definition.fields, {}, &Field::value);
            require(reader.value(shared, "min_value").number == range.min->value &&
                    reader.value(shared, "max_value").number == range.max->value, "Mojom numeric bounds");
        }
        std::optional<Reference> default_field;
        for (size_t field_index = 0; field_index < fields.size(); ++field_index) {
            const auto id_field = fields[field_index];
            const auto &field = definition.fields[field_index];
            const auto symbol = module_name + '.' + definition.name + '.' + field.name;
            const auto value = reader.property(values, symbol);
            const auto &initializer = reader.value(id_field, "value");
            bool matches_initializer = initializer.type == Type::None;
            if (field.alias) {
                const auto alias_symbol = module_name + '.' + definition.name + '.' + *field.alias;
                matches_initializer = reader.property(id_field, "value") ==
                                      reader.property(values, alias_symbol);
            } else if (field.initializer) {
                matches_initializer = initializer.type == Type::Text && initializer.text == *field.initializer;
            }
            require(reader.at(id_field).text == "mojom.generate.module.EnumField" &&
                    reader.value(id_field, "mojom_name").text == field.name &&
                    reader.value(id_field, "numeric_value").number == field.value &&
                    matches_initializer,
                    "Mojom field initializer or resolved numeric value");
            verifyAttributes(reader, reader.property(id_field, "attributes"), field.attributes);
            if (field.attributes.contains("Default"))
                default_field = id_field;
            require(reader.at(value).text == "mojom.generate.module.EnumValue" &&
                    reader.property(value, "module") == module && reader.property(value, "enum") == id &&
                    reader.property(value, "field") == id_field,
                    "Named enum values must refer to the same field, enum, and module objects");
        }
        require(default_field ? reader.property(shared, "default_field") == *default_field
                              : reader.value(shared, "default_field").type == Type::None,
                "An extensible Mojo enum must refer to its declared default field");
    }
    require(reader.at(values).properties.size() == field_count, "Mojom named enum values");
}

} // namespace

int main(int argc, char **argv)
{
    if (argc != 5)
        return 2;
    try {
        const auto [module_name, enums] = readSource(argv[1]);
        const auto bytes = readFile(argv[2]);
        ModuleReader reader(bytes);
        const auto module = reader.read();
        verify(reader, module, argv[3], argv[4], module_name, enums);
        std::cout << "Verified Mojom enum module " << argv[3] << '\n';
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
