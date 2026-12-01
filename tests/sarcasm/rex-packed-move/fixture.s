.text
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
