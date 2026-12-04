#define _GNU_SOURCE 1

#include <dlfcn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdfil.h>

struct frame_location {
    const void *return_address;
    void *native_cfa;
    uintptr_t managed_stack;
};

__attribute__((noinline)) static void capture_frame(struct frame_location *location)
{
    location->return_address = __builtin_return_address(0);
    location->native_cfa = __builtin_dwarf_cfa();
    location->managed_stack = (uintptr_t)zstack_pointer();
}

int main(void)
{
    struct frame_location first, second;
    capture_frame(&first);
    capture_frame(&second);

    Dl_info first_module = {0}, second_module = {0};
    const bool same_module = dladdr(first.return_address, &first_module) &&
                             dladdr(second.return_address, &second_module) &&
                             first_module.dli_fbase == second_module.dli_fbase;
    const uintptr_t pc_change = (uintptr_t)second.return_address - (uintptr_t)first.return_address;
    const bool stable_cfa = first.native_cfa && first.native_cfa == second.native_cfa;
    const bool separate_stacks = first.managed_stack && first.managed_stack == second.managed_stack &&
                                 (uintptr_t)first.native_cfa != first.managed_stack;
    const bool address_only = !zhasvalidcap(first.native_cfa) && !zhasvalidcap(second.native_cfa);

    if (!same_module || !pc_change || pc_change > 4096 || !stable_cfa || !separate_stacks || !address_only) {
        fprintf(stderr, "Expected distinct return addresses and a stable native CFA separate from the managed stack\n");
        return 1;
    }
    puts("Native CFA and return addresses passed");
    return 0;
}
