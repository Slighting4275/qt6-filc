#include "service.mojom-blink.h"
#include "service.mojom.h"

#include "mojom-module-reader.h"

#include <concepts>
#include <string>

using example::policy::Policy;

static_assert(std::same_as<decltype(example::service::kSelected), const Policy>);
static_assert(example::service::kLocal == example::service::Local::kValue);
static_assert(example::service::kSelected == Policy::EXPECTED_POLICY);
static_assert(example::service::blink::kSelected == Policy::EXPECTED_POLICY);
static_assert(example::service::Service::kServiceSandbox == Policy::EXPECTED_POLICY);
static_assert(example::service::blink::Service::kServiceSandbox == Policy::EXPECTED_POLICY);

int main(int argc, char **argv)
{
    if (argc != 3)
        return 1;

    const auto bytes = mojom_module_test::readFile(argv[1]);
    mojom_module_test::ModuleReader module(bytes);
    const auto root = module.read();
    const auto values = module.property(root, "values");
    const auto localValue = module.property(values, "example.service.Local.kValue");
    const auto selectedValue = module.property(values, std::string("example.policy.Policy.") + argv[2]);
    const auto &constants = module.value(root, "constants").items;
    const auto &interfaces = module.value(root, "interfaces").items;
    if (constants.size() != 2 || interfaces.size() != 1)
        return 2;

    const auto service = module.property(interfaces.front(), "shared_definition");
    const auto attributes = module.property(service, "attributes");
    if (module.property(constants.front(), "value") != localValue ||
            module.property(constants.back(), "kind") != module.property(selectedValue, "enum") ||
            module.property(constants.back(), "value") != selectedValue ||
            module.property(attributes, "ServiceSandbox") != constants.back())
        return 3;

    return 0;
}
