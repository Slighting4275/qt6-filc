#include "llvm/Support/Allocator.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>

#include <stdfil.h>

int main()
{
    llvm::BumpPtrAllocator arena;
    constexpr std::size_t alignment = 64;
    constexpr std::size_t sizes[] = {7, 33, 8192, 13};

    // Exercise a new slab, reuse of that slab, and a dedicated large slab.
    for (const std::size_t size : sizes) {
        auto *allocation = static_cast<unsigned char *>(arena.Allocate(size, llvm::Align(alignment)));
        if (!zhasvalidcap(allocation)) {
            std::fprintf(stderr, "Allocation of %zu bytes lost its slab capability\n", size);
            return 1;
        }
        if (reinterpret_cast<std::uintptr_t>(allocation) % alignment != 0) {
            std::fprintf(stderr, "Allocation of %zu bytes is misaligned\n", size);
            return 1;
        }
        allocation[0] = 4;
        allocation[size - 1] = 5;
        if (allocation[0] != 4 || allocation[size - 1] != 5)
            return 1;
    }

    std::puts("Bump allocator preserves aligned slab capabilities");
}
