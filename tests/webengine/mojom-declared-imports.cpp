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
        const auto &imports = reader.value(module, "imports").items;
        require(imports.size() == 1, "Expected one import declared by the dependency target");
        const auto imported = imports.front();
        const auto dependency = reader.property(reader.property(imported, "kinds"),
                                                "x:fixture.dependency.Declared");
        require(reader.property(reader.property(module, "imported_kinds"),
                                "x:fixture.dependency.Declared") == dependency &&
                reader.value(reader.property(imported, "metadata"), "webui_module_path").text ==
                        "chrome://resources/fixture/dependency",
                "The import must retain its definition and the dependency target's metadata");
        const auto definition = reader.property(dependency, "shared_definition");
        const auto &fields = reader.value(definition, "fields").items;
        require(fields.size() == 1 && reader.value(fields.front(), "mojom_name").text == "wide",
                "The imported record must use the dependency target's platform features");
        std::cout << "Verified declared Mojom imports and target-specific features\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
