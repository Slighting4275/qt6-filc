#include <stdint.h>
#include <stdio.h>
#include <stdfil.h>
#include <sys/mman.h>
#include <unistd.h>

int main(void)
{
    const long page_size = sysconf(_SC_PAGESIZE);
    ZASSERT(page_size > 0);
    const size_t page = (size_t)page_size;
    const size_t length = (UINT64_C(1) << 40) + 2 * (UINT64_C(1) << 36);
    unsigned char* reservation =
        mmap(NULL, length, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE,
             -1, 0);
    ZASSERT(reservation != MAP_FAILED);

    unsigned char* last = reservation + length - page;
    ZASSERT(mprotect(reservation, page, PROT_READ | PROT_WRITE) == 0);
    ZASSERT(mprotect(last, page, PROT_READ | PROT_WRITE) == 0);
    volatile unsigned char* first_byte = reservation;
    volatile unsigned char* last_byte = last;
    *first_byte = 0x23;
    *last_byte = 0x65;
    ZASSERT(*first_byte == 0x23 && *last_byte == 0x65);
    ZASSERT(zhasvalidcap(reservation) && zhasvalidcap(last));

    ZASSERT(munmap(reservation, length) == 0);
    ZASSERT(!zhasvalidcap(reservation) && !zhasvalidcap(last));
    puts("Large mapping released and both capabilities revoked");
}
