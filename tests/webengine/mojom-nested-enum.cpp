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
    const auto attributes = module.property(definition, "attributes");
    const auto treeId = module.property(kinds, "x:example.mojom.TreeId");
    const auto treeAttributes = module.property(module.property(treeId, "shared_definition"), "attributes");
    const auto &nested = module.value(definition, "enums").items;
    const auto &fields = module.value(definition, "fields").items;
    const auto values = module.property(root, "values");
    const auto stored = module.property(values, "example.mojom.Record.Disposition.kStore");
    if (module.value(attributes, "Uuid").text != "977807b3-17e0-4186-8398-deae1aeba2ec" ||
            module.value(attributes, "JavaClassName").text != "ReceiverRecord" ||
            module.value(attributes, "Stable").number != 1 ||
            module.value(treeAttributes, "Uuid").text != "8bc56bf8-a206-42b2-970f-60347a23e7fa" ||
            module.value(treeAttributes, "Stable").number != 1 ||
            nested.size() != 1 || nested.front() != disposition ||
            module.property(disposition, "parent_kind") != record ||
            module.property(stored, "parent_kind") != record ||
            module.property(stored, "enum") != disposition ||
            fields.size() != 5 || module.property(fields.front(), "default") != stored ||
            !module.value(root, "enums").items.empty()) {
        return 2;
    }
    const auto builtinIs = [&](mojom_module_test::Reference owner, std::string_view property,
                               std::string_view expected) {
        const auto reference = module.property(owner, property);
        return module.at(reference).text == "mojom.generate.module.BuiltinValue" &&
                module.value(reference, "value").text == expected;
    };
    const auto constant = module.value(root, "constants").items.at(0);
    const auto readingDefault = module.property(values, "example.mojom.kUnavailable");
    const auto versionDefault = module.property(fields.at(4), "default");
    if (!builtinIs(fields.at(1), "default", "double.INFINITY") ||
            !builtinIs(fields.at(2), "default", "double.NEGATIVE_INFINITY") ||
            module.property(fields.at(3), "default") != readingDefault ||
            module.property(readingDefault, "constant") != constant ||
            !builtinIs(constant, "value", "float.NAN") ||
            module.at(versionDefault).text != "mojom.generate.module.ConstantValue" ||
            module.value(versionDefault, "mojom_name").text != "kInvalidVersionId" ||
            module.value(module.property(versionDefault, "constant"), "value").text != "-1") {
        return 3;
    }
    return 0;
}
