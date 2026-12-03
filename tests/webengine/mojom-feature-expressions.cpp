#include "mojom-module-reader.h"

#include <initializer_list>
#include <iostream>

namespace {

using namespace mojom_module_test;

void verifyFields(const char *path, std::string_view type,
                  std::initializer_list<std::string_view> expected,
                  const char *expectedImport = nullptr)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    if (expectedImport) {
        const auto &imports = reader.value(module, "imports").items;
        if (*expectedImport) {
            require(imports.size() == 1 && reader.value(imports.front(), "path").text == expectedImport,
                    "The module must include the selected import");
        } else {
            require(imports.empty(), "The module must omit the inactive imports");
        }
    }
    const auto structure = reader.property(reader.property(module, "kinds"), type);
    const auto definition = reader.property(structure, "shared_definition");
    const auto &fields = reader.value(definition, "fields").items;
    require(fields.size() == expected.size(), "Unexpected active Mojom fields");
    size_t index = 0;
    for (const auto name : expected) {
        const auto &field = reader.value(fields[index], "mojom_name");
        require(field.text == name, "A Mojom feature condition selected the wrong field");
        ++index;
    }
}

} // namespace

int main(int argc, char **argv)
{
    if (argc != 7)
        return 2;
    try {
        constexpr auto pixmap = "x:gfx.mojom.NativePixmapHandle";
        constexpr auto selection = "x:fixture.mojom.Selection";
        verifyFields(argv[1], pixmap, {"planes", "modifier", "supports_zero_copy_webgpu_import"});
        verifyFields(argv[2], pixmap, {"planes", "modifier", "supports_zero_copy_webgpu_import"});
        verifyFields(argv[3], pixmap, {"planes", "buffer_collection_handle", "buffer_index", "ram_coherency"});
        verifyFields(argv[4], selection, {"both"}, "both.mojom");
        verifyFields(argv[5], selection, {}, "");
        verifyFields(argv[6], selection, {"neither"}, "neither.mojom");
        std::cout << "Verified Mojom feature expressions for Linux, ChromeOS, and Fuchsia\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
