#include <stdio.h>
#include <string.h>

#ifdef TEST_DATA
extern const unsigned char octa_data[32];

int main(void)
{
    const unsigned char expected[32] = {
        0xef, 0xcd, 0xab, 0x89, 0x67, 0x45, 0x23, 0x01,
        0x10, 0x32, 0x54, 0x76, 0x98, 0xba, 0xdc, 0xfe,
        0x23, 0x01,
    };
    if (memcmp(octa_data, expected, sizeof(expected)) != 0) {
        fputs(".octa data differs from its little-endian encoding\n", stderr);
        return 1;
    }
    puts(".octa data and zero padding passed");
}
#else
extern int octa_value(void);

int main(void)
{
    int actual = octa_value();
    printf(".octa function returned %d, expected 42\n", actual);
    return actual != 42;
}
#endif
