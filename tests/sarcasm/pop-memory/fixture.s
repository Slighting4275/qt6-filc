.text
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
