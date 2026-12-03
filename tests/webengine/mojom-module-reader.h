#pragma once

#include <bit>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mojom_module_test {

inline void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

inline std::string readFile(const char *path)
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
    int64_t number = 0;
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
            case 0x8a: {
                require(byte() == 5, "Expected a five-byte unsigned Mojom integer");
                const auto value = word();
                require(byte() == 0, "Expected a positive Mojom integer");
                push(Type::Number, {}, value);
                break;
            }
            case 'X': push(Type::Text, take(word())); break;
            case ')': push(Type::Tuple); break;
            case ']': push(Type::List); break;
            case '}': push(Type::Map); break;
            case 'c': {
                const auto package = line();
                push(Type::Global, package + '.' + line());
                break;
            }
            case 0x85: {
                const auto item = pop();
                push(Type::Tuple);
                nodes_[top()].items.push_back(item);
                break;
            }
            case 0x81: {
                const auto args = pop();
                require(at(args).type == Type::Tuple, "NEWOBJ expects a tuple");
                const auto global = pop();
                push(Type::Object, at(global).text);
                nodes_[top()].items = at(args).items;
                break;
            }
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
                const auto type = at(top()).type;
                require(at(key).type == Type::Text && (type == Type::Map || type == Type::OrderedMap),
                        "SETITEM expects a dictionary with text keys");
                require(nodes_[top()].properties.emplace(at(key).text, value).second,
                        "Duplicate pickle dictionary entry");
                break;
            }
            case '0': pop(); break;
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

    void push(Type type, std::string text = {}, int64_t number = 0)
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

} // namespace mojom_module_test
