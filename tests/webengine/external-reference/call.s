.text
.globl call_v8_compute
.type call_v8_compute, @function
call_v8_compute: ;! void(ptr, ptr)
    subq $8, %rsp
    .byte 0x48, 0x8b, 0x07 ;! load ptr
    movq %rsi, %rdi
    .byte 0xff, 0xd0 ;! void(ptr)
    addq $8, %rsp
    ret
.size call_v8_compute, .-call_v8_compute

.globl call_v8_new
.type call_v8_new, @function
call_v8_new: ;! ptr(ptr, ptr)
    subq $8, %rsp
    .byte 0x48, 0x8b, 0x07 ;! load ptr
    movq %rsi, %r8
    movl $41, %edi
    xorl %esi, %esi
    movl $17, %edx
    movl $8, %ecx
    .byte 0xff, 0xd0 ;! ptr(unsigned long, int, unsigned long, int, ptr)
    addq $8, %rsp
    ret
.size call_v8_new, .-call_v8_new

.globl call_v8_cpp_function
.type call_v8_cpp_function, @function
call_v8_cpp_function: ;! unsigned long(ptr, ptr, ptr)
    subq $8, %rsp
    .byte 0x48, 0x8b, 0x07 ;! load ptr
    movl $2, %edi
    .byte 0xff, 0xd0 ;! unsigned long(int, ptr, ptr)
    addq $8, %rsp
    ret
.size call_v8_cpp_function, .-call_v8_cpp_function

.globl read_v8_bytecode_size
.type read_v8_bytecode_size, @function
read_v8_bytecode_size: ;! int(ptr, unsigned long)
    .byte 0x48, 0x8b, 0x07 ;! load ptr
    movzbl (%rax,%rsi), %eax
    ret
.size read_v8_bytecode_size, .-read_v8_bytecode_size

.section .note.GNU-stack,"",@progbits
