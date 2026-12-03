#include "mojom-module-reader.h"

int main(int argc, char **argv)
{
    using namespace mojom_module_test;
    require(argc == 2, "Expected the URLLoader compiled module path");

    const auto bytes = readFile(argv[1]);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    const auto kinds = reader.property(module, "kinds");
    const auto loader = reader.property(kinds, "x:network.mojom.URLLoader");
    const auto definition = reader.property(loader, "shared_definition");
    const auto &constants = reader.value(definition, "constants").items;
    require(constants.size() == 1, "Expected one URLLoader interface constant");

    const auto constant = constants.front();
    require(reader.value(constant, "mojom_name").text == "kClientDisconnectReason" &&
            reader.value(constant, "value").text == "1" &&
            reader.property(constant, "parent_kind") == loader &&
            reader.property(constant, "kind") == reader.property(kinds, "u32"),
            "Expected the original URLLoader disconnect reason and parent kind");

    const auto values = reader.property(module, "values");
    const auto value = reader.property(values, "network.mojom.URLLoader.kClientDisconnectReason");
    require(reader.property(value, "constant") == constant &&
            reader.property(value, "parent_kind") == loader,
            "The scoped constant and interface must reference the same definition");
    const auto &methods = reader.value(definition, "methods").items;
    require(!methods.empty() && reader.value(methods.front(), "ordinal").number == 0,
            "An interface constant must preserve the first method ordinal");
}
