#include "crash_dump.h"

/*
 * Cortex-M0+ fault entry: restore a known MSP, then hand off to
 * crash_dump_capture(). Firmware-only; host tests compile crash_dump.c alone.
 */

extern uint32_t _estack;

void crash_dump_capture(const uint32_t *frame,
                        uint32_t exc_return,
                        uint32_t fault_type,
                        uint32_t aux) __attribute__((__noreturn__, used));

__attribute__((naked, noinline, __noreturn__)) void crash_dump_save(
    const uint32_t *frame __attribute__((unused)),
    uint32_t exc_return __attribute__((unused)),
    uint32_t fault_type __attribute__((unused)))
{
    __asm__ __volatile__(
        /* C needs a valid stack before it can validate or read r0. */
        "ldr   r3, =_estack         \n" /* Load the linker-defined stack top. */
        "mov   sp, r3               \n" /* Replace the faulted MSP with it. */
        "movs  r3, #0               \n" /* Clean r3 so aux does not take its value. */
        "b     crash_dump_capture   \n" /* Tail-call C while preserving r0-r2. */
    );
}

#define CRASH_FAULT_HANDLER(name, fault_code)                                            \
    __attribute__((weak, naked)) void name(void)                                         \
    {                                                                                    \
        __asm__ __volatile__(                                                            \
            "mov   r1, lr              \n" /* Copy EXC_RETURN before reusing lr. */      \
            "movs  r3, #4              \n" /* Build the EXC_RETURN bit-2 mask. */        \
            "tst   r3, r1              \n" /* Test whether PSP was active. */            \
            "bne   1f                  \n" /* Skip MSP selection when PSP was active. */ \
            "mrs   r0, msp             \n" /* Select the stacked frame on MSP. */        \
            "b     2f                  \n" /* Skip the alternate PSP selection. */       \
            "1:                        \n" /* PSP-active path. */                        \
            "mrs   r0, psp             \n" /* Select the stacked frame on PSP. */        \
            "2:                        \n" /* Common call path. */                       \
            "movs  r2, #" #fault_code                                                    \
            "\n" /* Pass CRASH_FAULT_HARDFAULT/NMI. */                                   \
            "b     crash_dump_save     \n" /* Enter the safe-stack C bridge. */          \
        );                                                                               \
    }

CRASH_FAULT_HANDLER(isr_hardfault, 1)
CRASH_FAULT_HANDLER(isr_nmi, 2)
