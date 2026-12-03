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
        const auto &constants = reader.value(module, "constants").items;
        require(constants.size() == 1, "Expected one URL module constant");
        const auto constant = constants.front();
        const auto values = reader.property(module, "values");
        const auto named = reader.property(values, "url.mojom.kMaxURLChars");
        require(reader.value(constant, "mojom_name").text == "kMaxURLChars" &&
                reader.value(constant, "value").text == "2097152" &&
                reader.property(constant, "kind") == reader.property(kinds, "u32") &&
                reader.property(named, "module") == module &&
                reader.property(named, "constant") == constant,
                "Expected the uint32 URL length limit and its named reference");
        const auto url = reader.property(kinds, "x:url.mojom.Url");
        const auto definition = reader.property(url, "shared_definition");
        const auto &fields = reader.value(definition, "fields").items;
        const auto &versions = reader.value(url, "versions").items;
        require(fields.size() == 1 && reader.value(fields.front(), "mojom_name").text == "url" &&
                reader.property(fields.front(), "kind") == reader.property(kinds, "s") &&
                versions.size() == 1 && reader.value(versions.front(), "num_bytes").number == 16,
                "Expected the URL string and its wire layout");
        std::cout << "Verified the Mojo URL length constant and wire layout\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
