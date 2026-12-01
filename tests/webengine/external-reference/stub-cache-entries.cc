#include <array>
#include <cstddef>
#include <cstdio>
#include <cstring>

#include "src/codegen/external-reference-table.h"
#include "src/ic/stub-cache.h"

namespace v8::internal {
namespace {

[[gnu::noinline]] Tagged_t ReadCacheField(const void* base, size_t offset) {
  Tagged_t value;
  std::memcpy(&value, static_cast<const char*>(base) + offset, sizeof(value));
  return value;
}

}  // namespace

int CheckStubCache() {
  using Table = ExternalReferenceTable;
  constexpr int first_entry = Table::kSizeIsolateIndependent +
                              Table::kExternalReferenceCountIsolateDependent +
                              Table::kIsolateAddressReferenceCount;
  StubCache cache(nullptr);
  Table external_references;
  int entry_count = first_entry;
  external_references.AddStubCache(cache, &entry_count);
  if (entry_count != first_entry + 6) return 19;

  int entry = first_entry;
  for (const auto table : {StubCache::kPrimary, StubCache::kSecondary}) {
    auto* first = cache.first_entry(table);
    const size_t last_index = table == StubCache::kPrimary
                                  ? StubCache::kPrimaryTableSize - 1
                                  : StubCache::kSecondaryTableSize - 1;
    const size_t last_offset = last_index * sizeof(StubCache::Entry);
    first->key = StrongTaggedValue(Tagged_t{14});
    first->value = TaggedValue(Tagged_t{16});
    first->map = StrongTaggedValue(Tagged_t{18});
    first[last_index].key = StrongTaggedValue(Tagged_t{24});
    first[last_index].value = TaggedValue(Tagged_t{26});
    first[last_index].map = StrongTaggedValue(Tagged_t{28});

    const std::array references{cache.key_reference(table),
                                cache.value_reference(table),
                                cache.map_reference(table)};
    const std::array<const void*, 3> fields{&first->key, &first->value,
                                            &first->map};
    for (size_t i = 0; i < references.size(); ++i) {
      const auto reference = ExternalReference::Create(references[i]);
      const auto expected = reinterpret_cast<Address>(fields[i]);
      if (reference.address() != expected ||
          external_references.address(entry) != expected) {
        return 20;
      }

      const auto* slot = reinterpret_cast<const char*>(&external_references) +
                         Table::OffsetOfEntry(entry++);
      const void* table_pointer;
      static_assert(sizeof(table_pointer) == Table::kEntrySize);
      std::memcpy(&table_pointer, slot, sizeof(table_pointer));
      const auto* factory_pointer =
          reinterpret_cast<const void*>(reference.table_entry());
      for (const auto* pointer : {factory_pointer, table_pointer}) {
        if (ReadCacheField(pointer, 0) != 14 + 2 * i ||
            ReadCacheField(pointer, last_offset) != 24 + 2 * i) {
          std::fprintf(stderr, "Incorrect stub cache field %zu in table %d\n",
                       i, static_cast<int>(table));
          return 21;
        }
      }
    }
  }
  std::puts("V8 stub cache references retained their field capabilities");
  return 0;
}

}  // namespace v8::internal
