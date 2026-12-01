.text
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
