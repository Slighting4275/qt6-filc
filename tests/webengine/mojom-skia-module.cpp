#include "mojom-module-reader.h"

#include <iostream>

int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    try {
        using namespace mojom_module_test;
        const auto bytes = readFile(argv[1]);
        ModuleReader reader(bytes);
        const auto module = reader.read();
        const auto kinds = reader.property(module, "kinds");
        const auto buffer = reader.property(reader.property(module, "imported_kinds"),
                                            "x:mojo_base.mojom.BigBuffer");
        const auto verify = [&](std::string_view type, std::string_view previousName) {
            const auto structure = reader.property(kinds, type);
            const auto definition = reader.property(structure, "shared_definition");
            const auto attributes = reader.property(definition, "attributes");
            const auto &fields = reader.value(definition, "fields").items;
            const auto &versions = reader.value(structure, "versions").items;
            require(reader.value(attributes, "Stable").number == 1 &&
                    reader.value(attributes, "RenamedFrom").text == previousName &&
                    fields.size() == 3 && reader.property(fields.back(), "kind") == buffer &&
                    versions.size() == 1 && reader.value(versions.front(), "num_bytes").number == 40,
                    "Expected the stable Skia name, imported buffer, and bitmap wire layout");
        };
        verify("x:skia.mojom.BitmapWithArbitraryBpp", "skia.mojom.Bitmap");
        verify("x:skia.mojom.BitmapMappedFromTrustedProcess", "skia.mojom.UnsafeBitmap");
        std::cout << "Verified Skia bitmap schema names and wire layout\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
