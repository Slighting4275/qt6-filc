.text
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
