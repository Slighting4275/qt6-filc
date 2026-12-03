#include "mojom-module-reader.h"

#include <array>
#include <iostream>

namespace {

using namespace mojom_module_test;

void checkPath(const char *path, std::string_view feature, std::string_view kind)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    const auto kinds = reader.property(module, "kinds");
    const auto &structs = reader.value(module, "structs").items;
    constexpr std::array names{"FilePath", "RelativeFilePath"};
    require(structs.size() == names.size(), "Expected both Mojo path structures");
    for (size_t index = 0; index < names.size(); ++index) {
        const auto structure = structs[index];
        const auto shared = reader.property(structure, "shared_definition");
        const auto &fields = reader.value(shared, "fields").items;
        require(reader.value(shared, "mojom_name").text == names[index] && fields.size() == 1,
                "A path structure must contain one active field");
        const auto field = fields.front();
        const auto attributes = reader.property(field, "attributes");
        require(reader.value(field, "mojom_name").text == "path" &&
                reader.value(field, "ordinal").number == 0 &&
                reader.property(field, "kind") == reader.property(kinds, kind) &&
                reader.value(attributes, "EnableIf").text == feature,
                "The selected path field must preserve its kind, ordinal, and condition");
        const auto &versions = reader.value(structure, "versions").items;
        require(versions.size() == 1 && reader.value(versions.front(), "num_bytes").number == 16,
                "The path retains its version-zero wire size");
    }
}

void checkPump(const char *path, std::string_view feature = {}, std::string_view extraField = {})
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    const auto &enums = reader.value(module, "enums").items;
    require(enums.size() == 1, "Expected the message pump enum");
    const auto shared = reader.property(enums.front(), "shared_definition");
    const auto &fields = reader.value(shared, "fields").items;
    constexpr std::array names{"kDefault", "kUi", "kCustom", "kIo"};
    require(reader.value(shared, "mojom_name").text == "MessagePumpType" &&
            fields.size() == names.size() + !extraField.empty(),
            "The message pump enum must retain the active fields");
    for (size_t index = 0; index < fields.size(); ++index) {
        const auto expected = index < names.size() ? names[index] : extraField;
        const auto field = fields[index];
        require(reader.value(field, "mojom_name").text == expected &&
                reader.value(field, "numeric_value").number == static_cast<int64_t>(index),
                "Feature selection must retain the Mojom enum value order");
    }
    if (!extraField.empty())
        require(reader.value(reader.property(fields.back(), "attributes"), "EnableIf").text ==
                feature, "The platform message pump field must retain its condition");
}

} // namespace

int main(int argc, char **argv)
{
    if (argc != 6)
        return 2;
    try {
        checkPath(argv[1], "file_path_is_string", "s");
        checkPath(argv[2], "file_path_is_string16", "a:u16");
        checkPump(argv[3]);
        checkPump(argv[4], "is_android", "kJava");
        checkPump(argv[5], "is_mac", "kNsRunloop");
        std::cout << "Verified Mojo path and message pump feature selection\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
