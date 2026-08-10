/*
 * Example: firmware without bootloader but with opt-in allocator.
 *
 * Links stm32c011::firmware_direct + stm32c011::malloc.
 * Demonstrates malloc, calloc, realloc, and free. The .noinit
 * variable keeps one result observable in the debugger and prevents
 * the compiler from optimizing the allocations away.
 */

#include "malloc.h"
#include "system.h"

__attribute__((section(".noinit")))
static uint32_t observed;

int main(void)
{
    void *p = malloc(16);
    void *z = calloc(1, 32);

    if (z != NULL) {
        observed = ((uint8_t *)z)[0];
    }

    free(realloc(p, 64));
    free(z);

    system_halt();
}
