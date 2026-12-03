#include "example/nested.mojom-blink.h"
#include "example/nested.mojom.h"

#include "mojom-module-reader.h"

#include <type_traits>

namespace ordinary = example::mojom;
namespace renderer = example::mojom::blink;

using Disposition = ordinary::Record::Disposition;

static_assert(std::is_same_v<Disposition, renderer::Record::Disposition>);
static_assert(std::is_same_v<decltype(ordinary::Record::disposition), Disposition>);
static_assert(std::is_same_v<decltype(ordinary::Envelope::dispositions), std::vector<Disposition>>);
static_assert(std::is_same_v<decltype(renderer::Envelope::dispositions), blink::Vector<Disposition>>);
static_assert(static_cast<int>(Disposition::kStore) == 2);
static_assert(Disposition::kUseCached == Disposition::kStore);

int main(int argc, char **argv)
{
    if (argc != 2)
        return 1;
    const auto bytes = mojom_module_test::readFile(argv[1]);
    mojom_module_test::ModuleReader module(bytes);
    const auto root = module.read();
    const auto kinds = module.property(root, "kinds");
    const auto record = module.property(kinds, "x:example.mojom.Record");
    const auto disposition = module.property(kinds, "x:example.mojom.Record.Disposition");
    const auto definition = module.property(record, "shared_definition");
    const auto &nested = module.value(definition, "enums").items;
    const auto &fields = module.value(definition, "fields").items;
    const auto values = module.property(root, "values");
    const auto stored = module.property(values, "example.mojom.Record.Disposition.kStore");
    if (nested.size() != 1 || nested.front() != disposition ||
            module.property(disposition, "parent_kind") != record ||
            module.property(stored, "parent_kind") != record ||
            module.property(stored, "enum") != disposition ||
            fields.size() != 1 || module.property(fields.front(), "default") != stored ||
            !module.value(root, "enums").items.empty()) {
        return 2;
    }
    return 0;
}
