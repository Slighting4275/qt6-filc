#pragma once

#include <string_view>

// Text inputs for the assembler under test.
namespace SarcasmInput {

inline constexpr std::string_view OctaData = R"fixture(.section .rodata
.globl octa_data
.type octa_data, @object
octa_data:
    .octa 0xfedcba98765432100123456789abcdef, 0x123
.size octa_data, .-octa_data
.section .note.GNU-stack,"",@progbits
)fixture";

inline constexpr std::string_view OctaCode = R"fixture(.text
.globl octa_value
.type octa_value, @function
octa_value: ;! int()
    xor %eax, %eax
    .octa 0x90909090909090909090900000002ab8
    ret
.size octa_value, .-octa_value
.section .note.GNU-stack,"",@progbits
)fixture";

inline constexpr std::string_view PopMemory = R"fixture(.text
.globl pop_stores
.type pop_stores, @function
pop_stores: ;! void(ptr, long, long)
    pushq %rsi
    pushq %rdx
    movq %rdi, %rdx
    .byte 0x8f, 0x02, 0x8f, 0x42, 0x08 # popq (%rdx); popq 8(%rdx)
    ret
.size pop_stores, .-pop_stores
.section .note.GNU-stack,"",@progbits
)fixture";

inline constexpr std::string_view RawIndirectCall = R"fixture(.text
.globl call_raw_rax
.type call_raw_rax, @function
call_raw_rax: ;! int(ptr, int)
    subq $8, %rsp
    movq %rdi, %rax
    movl %esi, %edi
    .byte 0x90
    .byte 0xff, 0xd0 ;! int(int)
    .byte 0x83, 0xc0, 0x01
    addq $8, %rsp
    ret
.size call_raw_rax, .-call_raw_rax

.globl call_raw_pair
.type call_raw_pair, @function
call_raw_pair: ;! int(ptr, ptr, int)
    pushq %rbx
    movq %rdi, %rax
    movq %rsi, %rbx
    movl %edx, %edi
    # Call %rax, put its pointer result in %rdi, then call %r11.
    .byte 0xff, 0xd0 ;! ptr(int)
    .byte 0x48, 0x89, 0xc7, 0x49, 0x89, 0xdb
    .byte 0x41, 0xff, 0xd3 ;! int(ptr)
    popq %rbx
    ret
.size call_raw_pair, .-call_raw_pair
.section .note.GNU-stack,"",@progbits
)fixture";

inline constexpr std::string_view RexPackedMove = R"fixture(.text
.globl v8_store_roundtrip
.type v8_store_roundtrip, @function
v8_store_roundtrip: ;! double(double)
    subq $16, %rsp
    # The first packed store in V8's x64 eager deoptimization builtin.
    .byte 0xf3, 0x48, 0x0f, 0x7f, 0x04, 0x24
    xorpd %xmm0, %xmm0
    movsd (%rsp), %xmm0
    addq $16, %rsp
    ret
.size v8_store_roundtrip, .-v8_store_roundtrip

.globl extended_movdqu_roundtrip
.type extended_movdqu_roundtrip, @function
extended_movdqu_roundtrip: ;! double(double, double)
    subq $16, %rsp
    movsd %xmm0, %xmm8
    movsd %xmm1, %xmm0
    movsd %xmm1, %xmm9
    .byte 0xf3, 0x4c, 0x0f, 0x7f, 0x04, 0x24 # movdqu %xmm8, (%rsp)
    .byte 0xf3, 0x4c, 0x0f, 0x6f, 0x0c, 0x24 # movdqu (%rsp), %xmm9
    movsd %xmm9, %xmm0
    addq $16, %rsp
    ret
.size extended_movdqu_roundtrip, .-extended_movdqu_roundtrip

.globl extended_movdqa_copy
.type extended_movdqa_copy, @function
extended_movdqa_copy: ;! double(double, double)
    movsd %xmm0, %xmm8
    movsd %xmm1, %xmm9
    .byte 0x66, 0x4d, 0x0f, 0x6f, 0xc8 # movdqa %xmm8, %xmm9
    movsd %xmm9, %xmm0
    ret
.size extended_movdqa_copy, .-extended_movdqa_copy
.section .note.GNU-stack,"",@progbits
)fixture";

inline constexpr std::string_view RipRelativeLea = R"fixture(.text
.globl references_same_instruction
.type references_same_instruction, @function
references_same_instruction: ;! int()
    # V8's forward LEA reaches the last NOP after a 16-byte gap.
    # The following LEA refers back to the same NOP.
    .byte 0x4c, 0x8d, 0x15, 0x10, 0x00, 0x00, 0x00
    .byte 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90
    .byte 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90
    .byte 0x90
    .byte 0x48, 0x8d, 0x05, 0xf8, 0xff, 0xff, 0xff
    cmpq %r10, %rax
    sete %al
    movzbl %al, %eax
    ret
.size references_same_instruction, .-references_same_instruction
.section .note.GNU-stack,"",@progbits
)fixture";

inline constexpr std::string_view StackSlotRestore = R"fixture(.text
.globl restore_xmm
.type restore_xmm, @function
restore_xmm: ;! double(double, ptr)
    subq $16, %rsp
    movdqu %xmm0, (%rsp)
    movq %rsp, %r10
    subq $8, %rsp
    andq $-16, %rsp
    movq %r10, (%rsp)
    call *%rdi ;! void()
    movq (%rsp), %rsp
    xorpd %xmm0, %xmm0
    movsd (%rsp), %xmm0
    addq $16, %rsp
    ret
.size restore_xmm, .-restore_xmm
.section .note.GNU-stack,"",@progbits
)fixture";

inline constexpr std::string_view StackSlotReuse = R"fixture(.text
.globl restore_reused
.type restore_reused, @function
restore_reused: ;! int(int, ptr)
    subq $24, %rsp
    movl %edi, 16(%rsp)
    movl 16(%rsp), %edi
    addq $24, %rsp

    # Reserve the same word again after releasing the original frame.
    movq %rsp, %r10
    subq $8, %rsp
    andq $-16, %rsp
    movq %r10, (%rsp)
    call *%rsi ;! int(int)
    movq (%rsp), %rsp
    ret
.size restore_reused, .-restore_reused
.section .note.GNU-stack,"",@progbits
)fixture";

}  // namespace SarcasmInput
