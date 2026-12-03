#include "mojom-module-reader.h"

#include <iostream>

namespace {

using namespace mojom_module_test;

void verifyLayout(const char *path)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    const auto record = reader.property(reader.property(module, "kinds"), "x:fixture.mojom.Layout");
    const auto &fields = reader.value(reader.property(record, "shared_definition"), "fields").items;
    const auto &wire = reader.value(reader.property(record, "packed"), "packed_fields_in_ordinal_order").items;
    const auto &versions = reader.value(record, "versions").items;
    require(fields.size() == 4 && wire.size() == 7 && versions.size() == 2,
            "Nullable scalars must add a presence bit while preserving the schema's fields");

    struct ExpectedField {
        std::string_view name;
        int32_t offset;
        int32_t bit;
    };
    const ExpectedField expected[]{
        {"required", 0, 0}, {"number_$flag", 0, 1}, {"number_$value", 4, 0},
        {"marked_$flag", 0, 2}, {"marked_$value", 0, 3},
        {"epoch_$flag", 0, 4}, {"epoch_$value", 8, 0},
    };
    for (size_t index = 0; index < wire.size(); ++index) {
        const auto field = reader.property(wire[index], "field");
        require(reader.value(field, "mojom_name").text == expected[index].name &&
                reader.value(wire[index], "offset").number == expected[index].offset &&
                reader.value(wire[index], "bit").number == expected[index].bit,
                "Unexpected position for a packed nullable scalar field");
    }
    for (size_t index = 1; index < wire.size(); index += 2) {
        require(reader.property(wire[index], "linked_value_packed_field") == wire[index + 1] &&
                reader.property(wire[index], "original_field") == fields[(index + 1) / 2] &&
                reader.property(wire[index + 1], "original_field") == fields[(index + 1) / 2],
                "A nullable field's presence flag must link to the same schema field and its value");
    }
    require(reader.value(versions[0], "num_bytes").number == 16 &&
            reader.value(versions[0], "num_fields").number == 3 &&
            reader.value(versions[0], "num_packed_fields").number == 5 &&
            reader.value(versions[1], "num_bytes").number == 24 &&
            reader.value(versions[1], "num_fields").number == 4 &&
            reader.value(versions[1], "num_packed_fields").number == 7,
            "Nullable scalars must preserve the expected wire sizes at each version");

    const auto kinds = reader.property(module, "kinds");
    const auto enumRecord = reader.property(kinds, "x:fixture.mojom.EnumLayout");
    const auto original = reader.property(kinds, "x:fixture.mojom.State");
    const auto optional = reader.property(kinds, "?x:fixture.mojom.State");
    require(reader.value(optional, "is_nullable").number == 1 &&
            reader.property(original, "shared_definition") == reader.property(optional, "shared_definition"),
            "Optional enums must retain the original enum definition and range");

    const auto enumPack = reader.property(enumRecord, "packed");
    const auto &enumWire = reader.value(enumPack, "packed_fields_in_ordinal_order").items;
    require(enumWire.size() == 6 &&
            reader.property(enumWire[0], "linked_value_packed_field") == enumWire[1] &&
            reader.property(reader.property(enumWire[1], "field"), "kind") == original,
            "Optional enum fields must serialize an existing non-nullable enum after their presence bit");
    const auto nested = reader.property(kinds, "?x:fixture.mojom.EnumLayout.Nested");
    require(reader.property(nested, "parent_kind") == enumRecord &&
            reader.property(reader.property(enumWire[5], "field"), "kind") ==
                reader.property(kinds, "x:fixture.mojom.EnumLayout.Nested"),
            "A nullable nested enum must retain its parent and non-nullable wire kind");
}

} // namespace

int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    try {
        verifyLayout(argv[1]);
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
