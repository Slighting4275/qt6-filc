#include "mojom-module-reader.h"

#include <algorithm>
#include <array>
#include <iostream>
#include <optional>
#include <span>

#ifndef __FILC__
#error Build this test with Fil-C.
#endif

namespace {

using namespace mojom_module_test;

struct Field {
    std::string_view name;
    std::string_view kind;
    int32_t offset;
    int32_t size;
    int32_t bit = 0;
};

Reference verifyStruct(const ModuleReader &reader, Reference module, std::string_view name,
                       std::span<const Field> expected, std::span<const size_t> packedOrder,
                       int32_t payloadSize, bool stable)
{
    const auto kinds = reader.property(module, "kinds");
    const auto spec = "x:" + reader.value(module, "mojom_namespace").text + '.' + std::string(name);
    const auto structure = reader.property(kinds, spec);
    require(reader.at(structure).text == "mojom.generate.module.Struct" &&
            reader.property(structure, "module") == module &&
            reader.value(structure, "spec").text == spec &&
            reader.value(structure, "exported").number == 1, "Struct kind identity");

    const auto shared = reader.property(structure, "shared_definition");
    const auto attributes = reader.property(shared, "attributes");
    require(stable ? reader.value(attributes, "Stable").number == 1
                   : reader.at(attributes).type == Type::None, "Struct stable attribute");
    const auto &fields = reader.value(shared, "fields").items;
    const auto packed = reader.property(structure, "packed");
    const auto &ordinal = reader.value(packed, "packed_fields_in_ordinal_order").items;
    const auto &order = reader.value(packed, "packed_fields").items;
    require(reader.property(packed, "struct") == structure && fields.size() == expected.size() &&
            ordinal.size() == expected.size() && order.size() == packedOrder.size(),
            "Mojom struct field counts and references");
    std::vector<bool> padding(payloadSize, true);
    const auto &bytes = reader.value(structure, "bytes").items;
    require(bytes.size() == padding.size(), "Packed payload length");
    for (size_t index = 0; index < fields.size(); ++index) {
        const auto &field = expected[index];
        const auto &startingFields = reader.value(bytes.at(field.offset), "packed_fields").items;
        require(reader.value(fields[index], "mojom_name").text == field.name &&
                reader.value(fields[index], "ordinal").number == static_cast<int32_t>(index) &&
                reader.property(fields[index], "kind") == reader.property(kinds, field.kind) &&
                reader.property(ordinal[index], "field") == fields[index] &&
                reader.value(ordinal[index], "offset").number == field.offset &&
                reader.value(ordinal[index], "size").number == field.size &&
                reader.value(ordinal[index], "alignment").number == field.size &&
                reader.value(ordinal[index], "bit").number == field.bit &&
                reader.value(ordinal[index], "min_version").number == 0 &&
                order[index] == ordinal[packedOrder[index]] &&
                std::ranges::find(startingFields, ordinal[index]) != startingFields.end(),
                "Mojom field kind, offsets, byte references, and packing order");
        for (int32_t byte = field.offset; byte < field.offset + field.size; ++byte)
            padding.at(byte) = false;
    }
    for (size_t byte = 0; byte < bytes.size(); ++byte)
        require(reader.value(bytes[byte], "is_padding").number == padding[byte], "Struct byte padding");
    const auto &versions = reader.value(structure, "versions").items;
    require(versions.size() == 1 && reader.value(versions.front(), "version").number == 0 &&
            reader.value(versions.front(), "num_bytes").number == payloadSize + 8 &&
            reader.value(versions.front(), "num_fields").number == static_cast<int32_t>(expected.size()) &&
            reader.value(versions.front(), "num_packed_fields").number == static_cast<int32_t>(expected.size()),
            "Version wire size includes the Mojo struct header");
    return structure;
}

void verifyGeometry(const char *path)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    require(reader.value(module, "path").text == "ui/gfx/geometry/mojom/geometry.mojom" &&
            reader.value(module, "mojom_namespace").text == "gfx.mojom" &&
            reader.value(module, "structs").items.size() == 14 &&
            reader.value(reader.property(module, "metadata"), "webui_module_path").text ==
                    "chrome://resources/mojo/ui/gfx/geometry/mojom", "Geometry module identity");
    constexpr std::array<size_t, 2> two{0, 1};
    constexpr std::array<size_t, 4> four{0, 1, 2, 3};
    constexpr Field point[]{{"x", "i32", 0, 4}, {"y", "i32", 4, 4}};
    constexpr Field pointF[]{{"x", "f", 0, 4}, {"y", "f", 4, 4}};
    constexpr Field rect[]{{"x", "i32", 0, 4}, {"y", "i32", 4, 4},
                           {"width", "i32", 8, 4}, {"height", "i32", 12, 4}};
    constexpr Field quad[]{{"p1", "x:gfx.mojom.PointF", 0, 8},
                           {"p2", "x:gfx.mojom.PointF", 8, 8},
                           {"p3", "x:gfx.mojom.PointF", 16, 8},
                           {"p4", "x:gfx.mojom.PointF", 24, 8}};
    const auto &structs = reader.value(module, "structs").items;
    for (const auto reference : {verifyStruct(reader, module, "Point", point, two, 8, true),
                                 verifyStruct(reader, module, "PointF", pointF, two, 8, true),
                                 verifyStruct(reader, module, "Rect", rect, four, 16, true),
                                 verifyStruct(reader, module, "QuadF", quad, four, 32, false)}) {
        require(std::ranges::find(structs, reference) != structs.end(),
                "Geometry kind and declaration lists must share objects");
    }
}

void verifyPackingFixture(const char *path)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    constexpr Field fields[]{{"first", "b", 0, 1}, {"payload", "i64", 8, 8},
                             {"later", "b", 0, 1, 1}, {"middle", "i16", 2, 2},
                             {"last", "i8", 1, 1}};
    constexpr std::array<size_t, 5> order{0, 2, 4, 3, 1};
    verifyStruct(reader, module, "WideAndFlags", fields, order, 16, false);
}

void verifyReferenceFields(const char *path)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    constexpr Field fields[]{{"enabled", "b", 0, 1}, {"description", "?s", 8, 8},
                             {"memory", "?h:s", 4, 4}, {"bytes", "a:u8", 16, 8},
                             {"groups", "a:?a3:?s", 24, 8},
                             {"capacity", "?a4294967295:h:p", 32, 8},
                             {"copy", "a:u8", 40, 8}};
    constexpr std::array<size_t, 7> order{0, 2, 1, 3, 4, 5, 6};
    verifyStruct(reader, module, "ReferenceFields", fields, order, 48, true);

    const auto kinds = reader.property(module, "kinds");
    const auto verifyArray = [&](std::string_view spec, std::string_view element,
                                 std::optional<uint32_t> length) {
        const auto array = reader.property(kinds, spec);
        const auto shared = reader.property(array, "shared_definition");
        const auto &encodedLength = reader.value(shared, "length");
        require(reader.at(array).text == "mojom.generate.module.Array" &&
                reader.value(array, "spec").text == spec &&
                reader.value(array, "is_nullable").number == spec.starts_with('?') &&
                reader.property(shared, "kind") == reader.property(kinds, element) &&
                (length ? encodedLength.type == Type::Number && encodedLength.number == *length
                        : encodedLength.type == Type::None), "Mojom array definition");
        if (spec.starts_with('?'))
            require(shared == reader.property(reader.property(kinds, spec.substr(1)),
                                               "shared_definition"),
                    "Nullable arrays must share the non-nullable definition");
    };
    verifyArray("a:u8", "u8", {});
    verifyArray("a:?a3:?s", "?a3:?s", {});
    verifyArray("?a3:?s", "?s", 3);
    verifyArray("?a4294967295:h:p", "h:p", UINT32_MAX);
}

} // namespace

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4)
        return 2;
    try {
        verifyGeometry(argv[1]);
        verifyPackingFixture(argv[2]);
        if (argc == 4)
            verifyReferenceFields(argv[3]);
        std::cout << "Verified geometry structs and Mojom wire layout\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
