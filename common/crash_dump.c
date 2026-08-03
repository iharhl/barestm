#include "crash_dump.h"
#include "system.h"

/*
 * Crash-capture entry points.
 *
 * NMI_Handler and HardFault_Handler are defined here as strong symbols so
 * they override the weak NMI/HardFault aliases in startup.c for both the
 * bootloader and the firmware image.
 *
 * We call crash_dump_save() with:
 *     r0 = frame pointer (also the interrupted stack pointer)
 *     r1 = EXC_RETURN
 *     r2 = fault type (CRASH_FAULT_*)
 *
 * Never returns.
 */
void crash_dump_save(const uint32_t *frame,
                     uint32_t exc_return,
                     uint32_t fault_type) __attribute__((noreturn));

    
__attribute__((naked)) void HardFault_Handler(void)
{
    __asm__ __volatile__(
        "mrs   r0, psp         \n"
        "mrs   r1, msp         \n"
        "mov   r2, lr          \n"
        "movs  r3, #4          \n"
        "tst   r3, r2          \n"   /* EXC_RETURN bit 2                */
        "bne   1f              \n"   /* PSP was active -> r0 stays PSP  */
        "mov   r0, r1          \n"   /* MSP was active                  */
        "1:                    \n"
        "mov   r1, r2          \n"
        "movs  r2, #1          \n"   /* CRASH_FAULT_HARDFAULT           */
        "b     crash_dump_save \n"
    );
}

__attribute__((naked)) void NMI_Handler(void)
{
    __asm__ __volatile__(
        "mrs   r0, psp         \n"
        "mrs   r1, msp         \n"
        "mov   r2, lr          \n"
        "movs  r3, #4          \n"
        "tst   r3, r2          \n"   /* EXC_RETURN bit 2                */
        "bne   1f              \n"   /* PSP was active -> r0 stays PSP  */
        "mov   r0, r1          \n"   /* MSP was active                  */
        "1:                    \n"
        "mov   r1, r2          \n"
        "movs  r2, #2          \n"   /* CRASH_FAULT_NMI                 */
        "b     crash_dump_save \n"
    );
}

void crash_dump_save(const uint32_t *frame,
                     uint32_t exc_return,
                     uint32_t fault_type)
{
    crash_dump_t d;
    volatile uint32_t *dst = (volatile uint32_t *)CRASH_DUMP_BASE;
    unsigned int i;

    crash_dump_fill(&d, frame, exc_return, fault_type,
                    (uint32_t)(uintptr_t)frame);

    for (i = 0; i < sizeof(crash_dump_t) / sizeof(uint32_t); i++) {
        dst[i] = ((const uint32_t *)&d)[i];
    }

    system_halt();
}

int crash_dump_present(void)
{
    const volatile uint32_t *v = (const volatile uint32_t *)CRASH_DUMP_BASE;

    return v[0] == CRASH_DUMP_MAGIC && v[1] == CRASH_DUMP_VERSION;
}

void crash_dump_clear(void)
{
    ((volatile uint32_t *)CRASH_DUMP_BASE)[0] = 0;
}