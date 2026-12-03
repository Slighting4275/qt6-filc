#include "mojom-module-reader.h"

#include <algorithm>
#include <iostream>

namespace {

using namespace mojom_module_test;

void verifyControl(const char *path, std::string_view package, std::string_view recordSpec,
                   std::string_view containingSpec)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    const auto attributes = reader.property(module, "attributes");
    const auto kinds = reader.property(module, "kinds");
    const auto original = reader.property(kinds, recordSpec);
    const auto nullable = reader.property(kinds, "?" + std::string(recordSpec));
    const auto containing = reader.property(kinds, containingSpec);
    const auto definition = reader.property(containing, "shared_definition");
    const auto &fields = reader.value(definition, "fields").items;
    require(reader.value(attributes, "JavaPackage").text == package &&
            reader.value(nullable, "is_nullable").number == 1 &&
            reader.property(nullable, "shared_definition") ==
                    reader.property(original, "shared_definition") &&
            reader.property(nullable, "module") == module &&
            std::ranges::any_of(fields, [&](Reference field) {
                return reader.property(field, "kind") == nullable;
            }),
            "Expected the module package and a nullable field sharing the record definition");
}

void verifyNativeStruct(const char *path)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    const auto kinds = reader.property(module, "kinds");
    const auto structure = reader.property(kinds, "x:mojo.native.NativeStruct");
    const auto definition = reader.property(structure, "shared_definition");
    const auto attributes = reader.property(definition, "attributes");
    require(reader.value(definition, "custom_serializer").number == 1 &&
            reader.value(attributes, "CustomSerializer").number == 1,
            "Expected NativeStruct to retain its custom serializer");
}

} // namespace

int main(int argc, char **argv)
{
    if (argc != 4)
        return 2;
    try {
        verifyControl(argv[1], "org.chromium.mojo.bindings.interfacecontrol",
                      "x:mojo.interface_control.RunOutput",
                      "x:mojo.interface_control.RunResponseMessageParams");
        verifyNativeStruct(argv[2]);
        verifyControl(argv[3], "org.chromium.mojo.bindings.pipecontrol",
                      "x:mojo.pipe_control.DisconnectReason",
                      "x:mojo.pipe_control.PeerAssociatedEndpointClosedEvent");
        std::cout << "Verified module packages, nullable control records, and the native serializer\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
