.text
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
