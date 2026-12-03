#include "mojom-module-reader.h"

#include <iostream>

namespace {

using namespace mojom_module_test;

void verifyBinder(const char *path)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    const auto kinds = reader.property(module, "kinds");
    const auto &interfaces = reader.value(module, "interfaces").items;
    require(interfaces.size() == 1 &&
            interfaces[0] == reader.property(kinds, "x:mojo_base.mojom.Binder"),
            "Expected the Binder interface");
    const auto interfaceType = interfaces[0];
    const auto shared = reader.property(interfaceType, "shared_definition");
    const auto &methods = reader.value(shared, "methods").items;
    require(reader.value(interfaceType, "version").number == 0 &&
            reader.value(reader.property(shared, "attributes"), "Stable").number == 1 &&
            methods.size() == 1, "Binder must retain its stable, version-zero method");

    const auto method = methods[0];
    const auto &parameters = reader.value(method, "parameters").items;
    const auto receiver = reader.property(kinds, "x:mojo_base.mojom.GenericPendingReceiver");
    require(reader.property(method, "interface") == interfaceType &&
            reader.value(method, "mojom_name").text == "Bind" &&
            reader.value(method, "ordinal").number == 0 &&
            reader.value(method, "explicit_ordinal").number == 0 &&
            reader.at(reader.property(method, "response_parameters")).type == Type::None &&
            parameters.size() == 1 && reader.property(parameters[0], "kind") == receiver,
            "Bind must retain its ordinal and imported request type");
    const auto parameterStruct = reader.property(method, "param_struct");
    const auto definition = reader.property(parameterStruct, "shared_definition");
    const auto &fields = reader.value(definition, "fields").items;
    const auto &versions = reader.value(parameterStruct, "versions").items;
    require(reader.value(definition, "mojom_name").text == "Binder_Bind_Params" &&
            reader.value(parameterStruct, "exported").number == 0 &&
            fields.size() == 1 && reader.value(fields[0], "mojom_name").text == "receiver" &&
            reader.property(fields[0], "kind") == receiver &&
            versions.size() == 1 && reader.value(versions[0], "num_bytes").number == 16,
            "The Binder request needs its unexported packed parameter structure");
}

void verifyAssociatedReceiver(const char *path)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    const auto kinds = reader.property(module, "kinds");
    const auto endpoint = reader.property(kinds, "rca:x:mojo_base.mojom.GenericAssociatedInterface");
    const auto interfaceType = reader.property(kinds, "x:mojo_base.mojom.GenericAssociatedInterface");
    const auto &interfaces = reader.value(module, "interfaces").items;
    require(interfaces.size() == 1 && interfaces[0] == interfaceType &&
            reader.at(endpoint).text == "mojom.generate.module.PendingAssociatedReceiver" &&
            reader.property(reader.property(endpoint, "shared_definition"), "kind") == interfaceType,
            "The associated receiver must reference the local interface");
    const auto structure = reader.property(kinds, "x:mojo_base.mojom.GenericPendingAssociatedReceiver");
    const auto packed = reader.property(structure, "packed");
    const auto &order = reader.value(packed, "packed_fields_in_ordinal_order").items;
    require(order.size() == 2 &&
            reader.property(reader.property(order[1], "field"), "kind") == endpoint &&
            reader.value(order[1], "offset").number == 8 &&
            reader.value(order[1], "size").number == 4 &&
            reader.value(order[1], "alignment").number == 4,
            "The associated receiver must occupy one four-byte wire slot");
}

} // namespace

int main(int argc, char **argv)
{
    if (argc != 3)
        return 2;
    try {
        verifyBinder(argv[1]);
        verifyAssociatedReceiver(argv[2]);
        std::cout << "Verified Binder and associated receiver modules and wire layout\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
