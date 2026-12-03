#include "mojom-module-reader.h"

#include <iostream>
#include <string_view>

#ifdef QT_FILC_VERIFY_MOJOM_CPP_DEFAULTS
#include "ipc/constants.mojom-forward.h"
#include "services/network/public/mojom/source_location.mojom.h"
#include "services/service_manager/public/mojom/constants.mojom-forward.h"

static_assert(IPC::mojom::kRoutingIdNone == -2);
static_assert(service_manager::mojom::kSystemInstanceGroupHigh == 0xE90E5C501330C043ULL);
static_assert(service_manager::mojom::kSystemInstanceGroupLow == 0x82B0A84F50CF8D84ULL);
static_assert(std::string_view(service_manager::mojom::kServiceName) == "service_manager");
#endif

namespace {

using namespace mojom_module_test;

void verifyConstant(const char *path, std::string_view key, std::string_view spec,
                    std::string_view value)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    const auto kinds = reader.property(module, "kinds");
    const auto named = reader.property(reader.property(module, "values"), key);
    const auto constant = reader.property(named, "constant");
    require(reader.property(constant, "kind") == reader.property(kinds, spec) &&
            reader.value(constant, "value").text == value,
            "The Mojo constant must retain the declared kind and literal");
}

void verifySourceLocation(const char *path)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    const auto &structs = reader.value(module, "structs").items;
    require(structs.size() == 1, "Expected the source location structure");
    const auto definition = reader.property(structs.front(), "shared_definition");
    const auto &fields = reader.value(definition, "fields").items;
    require(fields.size() == 3 && reader.at(reader.property(fields[0], "default")).type == Type::None &&
            reader.value(fields[1], "default").text == "0" &&
            reader.value(fields[2], "default").text == "0",
            "Source line and column must retain their explicit zero defaults");
}

} // namespace

int main(int argc, char **argv)
{
    if (argc != 4)
        return 2;
    try {
        verifyConstant(argv[1], "IPC.mojom.kRoutingIdNone", "i32", "-2");
        verifyConstant(argv[2], "service_manager.mojom.kServiceName", "s", "\"service_manager\"");
        verifyConstant(argv[2], "service_manager.mojom.kSystemInstanceGroupHigh", "u64", "0xE90E5C501330C043");
        verifyConstant(argv[2], "service_manager.mojom.kSystemInstanceGroupLow", "u64", "0x82B0A84F50CF8D84");
        verifySourceLocation(argv[3]);
        std::cout << "Verified Mojo signed, unsigned, and string constants and field defaults\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
