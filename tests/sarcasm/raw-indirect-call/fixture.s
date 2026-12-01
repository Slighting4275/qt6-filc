.text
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
