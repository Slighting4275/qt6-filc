#include <array>
#include <cstddef>
#include <cstdio>
#include <string_view>

#include "src/codegen/external-reference-table.h"
#include "src/interpreter/bytecodes.h"

namespace v8::internal {

extern "C" int read_v8_bytecode_size(const void* slot, size_t offset);

int CheckBytecodeSizes() {
  using Table = ExternalReferenceTable;
  using interpreter::Bytecode;
  using interpreter::Bytecodes;
  using interpreter::OperandScale;

  Table table;
  int index = 1;
  const std::string_view name = "Bytecodes::bytecode_size_table_address";
  while (index < Table::kSizeIsolateIndependent && table.name(index) != name) {
    ++index;
  }
  if (index == Table::kSizeIsolateIndependent) return 16;

  const auto reference = ExternalReference::bytecode_size_table_address();
  std::array<Table::Entry, Table::kSizeIsolateIndependent> shared{};
  shared[index] = reference.table_entry();
  table.InitIsolateIndependent({shared.data(), shared.size()});
  if (table.address(index) != reference.address()) return 17;

  const auto* slot = reinterpret_cast<const char*>(&table) +
                     Table::OffsetOfEntry(index);
  for (const auto scale : {OperandScale::kSingle, OperandScale::kDouble,
                           OperandScale::kQuadruple}) {
    const size_t row = interpreter::BytecodeOperands::OperandScaleAsIndex(scale);
    for (int opcode = 0; opcode < Bytecodes::kBytecodeCount; ++opcode) {
      const size_t offset = row * Bytecodes::kBytecodeCount + opcode;
      const int expected = Bytecodes::Size(static_cast<Bytecode>(opcode), scale);
      if (read_v8_bytecode_size(slot, offset) != expected) {
        std::fprintf(stderr, "Incorrect bytecode size at table offset %zu\n",
                     offset);
        return 18;
      }
    }
  }
  std::puts(
      "V8 bytecode sizes stayed readable through the external-reference table");
  return 0;
}

}  // namespace v8::internal
