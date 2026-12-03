#include "mojom-module-reader.h"

#include <array>
#include <iostream>
#include <span>

namespace {

using namespace mojom_module_test;

void verifyImport(const char *path, std::string_view source, std::string_view kind,
                  std::span<const std::string_view> fieldNames, int64_t wireSize)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    const auto &imports = reader.value(module, "imports").items;
    require(imports.size() == 1 && reader.value(imports.front(), "path").text == source,
            "Expected the imported Mojom module");

    const auto sourceModule = imports.front();
    const auto sourceKinds = reader.property(sourceModule, "kinds");
    const auto kindReference = reader.property(sourceKinds, kind);
    const auto kinds = reader.property(module, "kinds");
    const auto importedKinds = reader.property(module, "imported_kinds");
    require(reader.at(importedKinds).type == Type::OrderedMap &&
            reader.at(importedKinds).properties.size() == 1 &&
            reader.property(importedKinds, kind) == kindReference &&
            reader.property(kinds, kind) == kindReference &&
            reader.property(kindReference, "module") == sourceModule,
            "The referenced kind must share its definition with the imported module");

    const auto &structs = reader.value(module, "structs").items;
    require(structs.size() == 1, "Expected one local structure");
    const auto structure = structs.front();
    const auto &versions = reader.value(structure, "versions").items;
    require(versions.size() == 1 && reader.value(versions[0], "num_bytes").number == wireSize,
            "The field must preserve the wire size of the imported kind");
    const auto &fields = reader.value(reader.property(structure, "shared_definition"), "fields").items;
    size_t matches = 0;
    for (const auto field : fields) {
        if (reader.property(field, "kind") == kindReference) {
            require(matches < fieldNames.size() &&
                    reader.value(field, "mojom_name").text == fieldNames[matches],
                    "The local field must preserve its imported kind");
            ++matches;
        }
    }
    require(matches == fieldNames.size(), "Expected all imported fields");
}

void verifyMixedModule(const char *path)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    const auto &enums = reader.value(module, "enums").items;
    const auto &structs = reader.value(module, "structs").items;
    require(enums.size() == 1 && structs.size() == 1, "Expected the error enum and struct");
    const auto kinds = reader.property(module, "kinds");
    const auto enumeration = enums.front();
    const auto enumDefinition = reader.property(enumeration, "shared_definition");
    const auto structure = structs.front();
    const auto structDefinition = reader.property(structure, "shared_definition");
    const auto &fields = reader.value(structDefinition, "fields").items;
    require(reader.value(enumDefinition, "mojom_name").text == "Code" &&
            reader.value(enumDefinition, "min_value").number == 1 &&
            reader.value(enumDefinition, "max_value").number == 16 &&
            reader.value(structDefinition, "mojom_name").text == "Error" &&
            fields.size() == 2 && reader.property(kinds, "x:mojo_base.mojom.Code") == enumeration &&
            reader.property(fields.front(), "kind") == enumeration,
            "The error struct must refer to the local enum definition");
    const auto value = reader.property(reader.property(module, "values"),
                                       "mojo_base.mojom.Code.kCancelled");
    require(reader.property(value, "enum") == enumeration &&
            reader.value(reader.property(value, "field"), "numeric_value").number == 1,
            "A named enum value must refer to the same enum and field objects");
    const auto packed = reader.property(structure, "packed");
    const auto &order = reader.value(packed, "packed_fields_in_ordinal_order").items;
    require(order.size() == 2 && reader.value(order.front(), "size").number == 4 &&
            reader.value(order.back(), "offset").number == 8,
            "An enum field must retain its four-byte wire representation");
}

void verifyOrdinalOrder(const char *path)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    const auto &structs = reader.value(module, "structs").items;
    require(structs.size() == 1, "Expected the explicit-ordinal fixture");
    const auto structure = structs.front();
    const auto packed = reader.property(structure, "packed");
    const auto &order = reader.value(packed, "packed_fields_in_ordinal_order").items;
    constexpr std::array names{"first", "second", "last"};
    constexpr std::array indices{1, 2, 0};
    constexpr std::array offsets{0, 4, 8};
    require(order.size() == names.size(), "Expected all packed fields");
    for (size_t ordinal = 0; ordinal < order.size(); ++ordinal) {
        const auto packedField = order[ordinal];
        const auto field = reader.property(packedField, "field");
        require(reader.value(packedField, "ordinal").number == static_cast<int64_t>(ordinal) &&
                reader.value(packedField, "index").number == indices[ordinal] &&
                reader.value(packedField, "offset").number == offsets[ordinal] &&
                reader.value(field, "mojom_name").text == names[ordinal],
                "Packing must follow ordinals and retain source field indices");
    }
}

void verifyBigBufferUnion(const char *path)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    const auto kinds = reader.property(module, "kinds");
    const auto &unions = reader.value(module, "unions").items;
    require(unions.size() == 1 && reader.at(unions.front()).text == "mojom.generate.module.Union" &&
            reader.property(kinds, "x:mojo_base.mojom.BigBuffer") == unions.front(),
            "Expected the BigBuffer union kind");
    const auto shared = reader.property(unions.front(), "shared_definition");
    const auto &fields = reader.value(shared, "fields").items;
    constexpr std::array names{"bytes", "shared_memory", "invalid_buffer"};
    constexpr std::array specs{"a:u8", "x:mojo_base.mojom.BigBufferSharedMemoryRegion", "b"};
    require(fields.size() == names.size() && reader.at(reader.property(shared, "default_field")).type ==
                Type::None && reader.value(reader.property(shared, "attributes"), "Stable").number == 1,
            "The BigBuffer union must retain its fields and stable attribute");
    for (size_t ordinal = 0; ordinal < fields.size(); ++ordinal) {
        const auto field = fields[ordinal];
        require(reader.at(field).text == "mojom.generate.module.UnionField" &&
                reader.value(field, "mojom_name").text == names[ordinal] &&
                reader.value(field, "ordinal").number == static_cast<int64_t>(ordinal) &&
                reader.property(field, "kind") == reader.property(kinds, specs[ordinal]),
                "A BigBuffer variant must retain its type and wire tag");
    }
}

void verifyValueContainers(const char *path)
{
    const auto bytes = readFile(path);
    ModuleReader reader(bytes);
    const auto module = reader.read();
    const auto kinds = reader.property(module, "kinds");
    const auto value = reader.property(kinds, "x:mojo_base.mojom.Value");
    const auto map = reader.property(kinds, "m[s][x:mojo_base.mojom.Value]");
    const auto array = reader.property(kinds, "a:x:mojo_base.mojom.Value");
    const auto mapDefinition = reader.property(map, "shared_definition");
    const auto arrayDefinition = reader.property(array, "shared_definition");
    const auto dictionary = reader.property(kinds, "x:mojo_base.mojom.DictionaryValue");
    const auto list = reader.property(kinds, "x:mojo_base.mojom.ListValue");
    const auto &unionFields = reader.value(reader.property(value, "shared_definition"), "fields").items;
    const auto storageKind = [&](Reference structure) {
        const auto &fields =
                reader.value(reader.property(structure, "shared_definition"), "fields").items;
        require(fields.size() == 1 && reader.value(fields.front(), "mojom_name").text == "storage",
                "The value container must expose its storage field");
        return reader.property(fields.front(), "kind");
    };
    require(reader.at(map).text == "mojom.generate.module.Map" &&
            reader.property(mapDefinition, "key_kind") == reader.property(kinds, "s") &&
            reader.property(mapDefinition, "value_kind") == value &&
            reader.property(arrayDefinition, "kind") == value &&
            storageKind(dictionary) == map && storageKind(list) == array &&
            unionFields.size() == 8 && reader.property(unionFields[6], "kind") == dictionary &&
            reader.property(unionFields[7], "kind") == list,
            "Recursive Mojo values must retain their dictionary, array, and union kind references");
}

} // namespace

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 5 && argc != 7 && argc != 8)
        return 2;
    try {
        constexpr std::string_view timeFields[] = {"last_modified", "last_accessed", "creation_time"};
        constexpr std::string_view pathField[] = {"path"};
        verifyImport(argv[1], "mojo/public/mojom/base/time.mojom", "x:mojo_base.mojom.Time",
                     timeFields, 48);
        verifyImport(argv[2], "mojo/public/mojom/base/file_path.mojom", "x:mojo_base.mojom.FilePath",
                     pathField, 16);
        if (argc >= 5) {
            verifyMixedModule(argv[3]);
            verifyOrdinalOrder(argv[4]);
        }
        if (argc >= 7) {
            constexpr std::string_view dataField[] = {"data"};
            verifyBigBufferUnion(argv[5]);
            verifyImport(argv[6], "mojo/public/mojom/base/big_buffer.mojom",
                         "x:mojo_base.mojom.BigBuffer", dataField, 24);
        }
        if (argc == 8)
            verifyValueContainers(argv[7]);
        std::cout << "Verified imported Mojo base structures and shared references\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
