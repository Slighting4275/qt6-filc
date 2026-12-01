#ifdef TEST_DATA
.section .rodata
.globl octa_data
.type octa_data, @object
octa_data:
    .octa 0xfedcba98765432100123456789abcdef, 0x123
.size octa_data, .-octa_data
#else
.text
.globl octa_value
.type octa_value, @function
octa_value: ;! int()
    xor %eax, %eax
    .octa 0x90909090909090909090900000002ab8
    ret
.size octa_value, .-octa_value
#endif
.section .note.GNU-stack,"",@progbits
