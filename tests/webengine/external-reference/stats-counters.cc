#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string_view>

#include "src/codegen/external-reference-table.h"
#include "src/logging/counters.h"

namespace v8::internal {
namespace {

int embedder_counter = 41;

int* LookupCounter(const char* name) {
  return std::string_view(name).ends_with("MegamorphicStubCacheProbes")
             ? &embedder_counter
             : nullptr;
}

[[gnu::noinline]] void IncrementCounter(void* counter) {
  uint32_t value;
  std::memcpy(&value, counter, sizeof(value));
  ++value;
  std::memcpy(counter, &value, sizeof(value));
}

}  // namespace

int CheckStatsCounters() {
  using Table = ExternalReferenceTable;
  Counters counters(nullptr);
  counters.ResetCounterFunction(LookupCounter);
  StatsCounter* enabled = counters.megamorphic_stub_cache_probes();
  StatsCounter* disabled = counters.megamorphic_stub_cache_misses();
  if (!enabled->Enabled() || disabled->Enabled()) return 22;

  const auto reference = ExternalReference::Create(enabled);
  if (reference.address() != reinterpret_cast<Address>(&embedder_counter)) {
    return 23;
  }
  IncrementCounter(reinterpret_cast<void*>(reference.table_entry()));
  if (enabled->Get() != 42) return 24;

  Table references;
  constexpr int first = Table::kSize - Table::kStatsCountersReferenceCount;
  int index = first;
  references.AddNativeCodeStatsCounters(counters, &index);
  if (index != Table::kSize) return 25;

  constexpr int define_own_slots = Table::kStubCacheReferenceCount / 3;
  constexpr std::string_view expected_names[] = {
      "DefineOwn StubCache::primary_->key",
      "DefineOwn StubCache::primary_->value",
      "DefineOwn StubCache::primary_->map",
      "DefineOwn StubCache::secondary_->key",
      "DefineOwn StubCache::secondary_->value",
      "DefineOwn StubCache::secondary_->map",
#define SC(name, caption) "StatsCounter::" #name,
      STATS_COUNTER_NATIVE_CODE_LIST(SC)
#undef SC
  };
  static_assert(std::size(expected_names) ==
                define_own_slots + Table::kStatsCountersReferenceCount);
  int entry_for_name = first - define_own_slots;
  for (const auto expected : expected_names) {
    const auto* actual =
        references.NameFromOffset(Table::OffsetOfEntry(entry_for_name));
    if (!actual || expected != actual) {
      std::fprintf(stderr, "Wrong external-reference name at slot %d: %s\n",
                   entry_for_name, actual ? actual : "<null>");
      return 26;
    }
    ++entry_for_name;
  }

  int enabled_index = -1;
  int disabled_index = -1;
  for (int entry = first; entry < index; ++entry) {
    const std::string_view name = references.name(entry);
    const bool active = name == "StatsCounter::megamorphic_stub_cache_probes";
    if (active) enabled_index = entry;
    if (name == "StatsCounter::megamorphic_stub_cache_misses") {
      disabled_index = entry;
    }
    const auto expected =
        active ? reinterpret_cast<Address>(&embedder_counter)
               : reinterpret_cast<Address>(&references.dummy_stats_counter_);
    if (references.address(entry) != expected) return 27;
  }
  if (enabled_index < first || disabled_index < first) return 28;

  const auto increment_slot = [&](int entry) {
    const auto* slot = reinterpret_cast<const char*>(&references) +
                       Table::OffsetOfEntry(entry);
    void* counter;
    static_assert(sizeof(counter) == Table::kEntrySize);
    std::memcpy(&counter, slot, sizeof(counter));
    IncrementCounter(counter);
  };
  const int unused_value = disabled->Get();
  increment_slot(enabled_index);
  increment_slot(disabled_index);
  if (enabled->Get() != 43 || references.dummy_stats_counter_ != 1 ||
      disabled->Get() != unused_value) {
    return 29;
  }
  std::puts("V8 counter slots preserved enabled and fallback storage");
  return 0;
}

}  // namespace v8::internal
