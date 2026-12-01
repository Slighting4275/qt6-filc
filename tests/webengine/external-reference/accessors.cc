#include <array>
#include <cstdio>
#include <cstring>

#include "include/v8-function-callback.h"
#include "src/codegen/external-reference-table.h"

namespace v8::internal {

namespace {
Address called_accessor;
}

// Supply callbacks with the production signatures so the table can link
// without the generated snapshot or a running isolate.
#define DEFINE_GETTER(Accessor)                                      \
  void Accessors::Accessor(Local<v8::Name>,                          \
                           const PropertyCallbackInfo<v8::Value>&) { \
    called_accessor = FUNCTION_ADDR(&Accessors::Accessor);           \
  }
#define DEFINE_INFO_GETTER(_, __, Name, ...) DEFINE_GETTER(Name##Getter)
ACCESSOR_INFO_LIST_GENERATOR(DEFINE_INFO_GETTER, /* not used */)
ACCESSOR_GETTER_LIST(DEFINE_GETTER)
#undef DEFINE_INFO_GETTER
#undef DEFINE_GETTER

#define DEFINE_SETTER(Accessor)                                        \
  void Accessors::Accessor(Local<v8::Name>, Local<v8::Value>,          \
                           const PropertyCallbackInfo<v8::Boolean>&) { \
    called_accessor = FUNCTION_ADDR(&Accessors::Accessor);             \
  }
ACCESSOR_SETTER_LIST(DEFINE_SETTER)
#undef DEFINE_SETTER

#define DEFINE_CALLBACK(_, Accessor, ...)                            \
  void Accessors::Accessor(const FunctionCallbackInfo<v8::Value>&) { \
    called_accessor = FUNCTION_ADDR(&Accessors::Accessor);           \
  }
ACCESSOR_CALLBACK_LIST_GENERATOR(DEFINE_CALLBACK, /* not used */)
#undef DEFINE_CALLBACK

template <typename Function, typename... Args>
bool CheckAccessor(const ExternalReferenceTable& table, int index,
                   Function expected, const Args&... args) {
  const Address expected_address = FUNCTION_ADDR(expected);
  if (table.address(index) != expected_address) return false;

  Function function;
  static_assert(sizeof(function) == ExternalReferenceTable::kEntrySize);
  const auto* slot = reinterpret_cast<const char*>(&table) +
                     ExternalReferenceTable::OffsetOfEntry(index);
  std::memcpy(&function, slot, sizeof(function));
  called_accessor = kNullAddress;
  function(args...);
  return called_accessor == expected_address;
}

int CheckAccessors() {
  using Table = ExternalReferenceTable;
  constexpr int first =
      Table::kSizeIsolateIndependent - Table::kAccessorReferenceCount;
  std::array<Table::Entry, Table::kSizeIsolateIndependent> shared{};
  int index = first;
  Table::AddAccessors(&index, {shared.data(), shared.size()});
  if (index != Table::kSizeIsolateIndependent) return 11;

  Table table;
  table.InitIsolateIndependent({shared.data(), shared.size()});
  index = first;
  const Local<v8::Name> name;
  const Local<v8::Value> value;
  const PropertyCallbackInfo<v8::Value> getter_info{};
  const PropertyCallbackInfo<v8::Boolean> setter_info{};
  const FunctionCallbackInfo<v8::Value> callback_info(nullptr, nullptr, 0);

#define CHECK_GETTER(Name)                                                 \
  if (!CheckAccessor(table, index++, &Accessors::Name, name, getter_info)) \
    return 12;
#define CHECK_INFO_GETTER(_, __, Name, ...) CHECK_GETTER(Name##Getter)
  ACCESSOR_INFO_LIST_GENERATOR(CHECK_INFO_GETTER, /* not used */)
  ACCESSOR_GETTER_LIST(CHECK_GETTER)
#undef CHECK_INFO_GETTER
#undef CHECK_GETTER

#define CHECK_SETTER(Name)                                          \
  if (!CheckAccessor(table, index++, &Accessors::Name, name, value, \
                     setter_info))                                  \
    return 13;
  ACCESSOR_SETTER_LIST(CHECK_SETTER)
#undef CHECK_SETTER

#define CHECK_CALLBACK(_, Name, ...)                                   \
  if (!CheckAccessor(table, index++, &Accessors::Name, callback_info)) \
    return 14;
  ACCESSOR_CALLBACK_LIST_GENERATOR(CHECK_CALLBACK, /* not used */)
#undef CHECK_CALLBACK

  if (index != Table::kSizeIsolateIndependent) return 15;
  std::puts("V8 accessor table preserved getters, setters, and callbacks");
  return 0;
}

}  // namespace v8::internal
