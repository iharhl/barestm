#include "crash_dump.h"
#include "cpu.h"

/*
 * Copy the stacked frame, r4-r11, MSP, and PSP into the dump, then
 * switch MSP to _estack.
 */

extern uint32_t _estack;

/* clang-format off */
ATTR_NAKED ATTR_NOINLINE ATTR_NORETURN
void crash_dump_save(
    const uint32_t *frame ATTR_UNUSED,
    uint32_t exc_return ATTR_UNUSED,
    uint32_t fault_type ATTR_UNUSED)
{
    __asm__ __volatile__(
        ".syntax unified                         \n"
        /* Keep the frame pointer in ip while clearing the commit marker first. */
        "mov   r12, r0                            \n"
        "ldr   r3, =" ASM_STRINGIFY(CRASH_DUMP_BASE) "\n"
        "movs  r0, #0                            \n"
        "str   r0, [r3, #0]                      \n"
        "mov   r0, r12                           \n"
        /* Save metadata while the incoming argument registers are intact. */
        "str   r1, [r3, #" ASM_STRINGIFY(CRASH_DUMP_OFFSET_EXC_RETURN) "] \n"
        "str   r2, [r3, #" ASM_STRINGIFY(CRASH_DUMP_OFFSET_FAULT_TYPE) "] \n"
        "str   r0, [r3, #" ASM_STRINGIFY(CRASH_DUMP_OFFSET_FAULT_SP) "] \n"

        /* Save all callee-saved registers before using low registers as scratch. */
        "ldr   r0, =" ASM_STRINGIFY(CRASH_DUMP_BASE + CRASH_DUMP_OFFSET_CALLEE) "\n"
        "stmia r0!, {r4-r7}                      \n"
        "mov   r4, r8                            \n"
        "mov   r5, r9                            \n"
        "mov   r6, r10                           \n"
        "mov   r7, r11                           \n"
        "stmia r0!, {r4-r7}                      \n"
        "mrs   r4, msp                           \n"
        "mrs   r5, psp                           \n"
        "ldr   r0, =" ASM_STRINGIFY(CRASH_DUMP_BASE + CRASH_DUMP_OFFSET_MSP) "\n"
        "str   r4, [r0, #0]                      \n"
        "str   r5, [r0, #" ASM_STRINGIFY(CRASH_DUMP_OFFSET_PSP - CRASH_DUMP_OFFSET_MSP) "] \n"

        /* Do crash_dump_frame_address_valid() check before touching the frame. */
        "ldr   r3, =" ASM_STRINGIFY(CRASH_DUMP_BASE) "\n"
        "ldr   r0, [r3, #" ASM_STRINGIFY(CRASH_DUMP_OFFSET_FAULT_SP) "] \n"
        "ldr   r1, =" ASM_STRINGIFY(CRASH_DUMP_END) "\n"
        "cmp   r0, r1                            \n"
        "blo   2f                                \n"
        "ldr   r1, =" ASM_STRINGIFY(CRASH_DUMP_RAM_END - CRASH_DUMP_FRAME_SIZE) "\n"
        "cmp   r0, r1                            \n"
        "bhi   2f                                \n"

        /* A valid frame is copied before the original MSP can be overwritten. */
        "ldr   r1, =" ASM_STRINGIFY(CRASH_DUMP_BASE + CRASH_DUMP_OFFSET_FRAME) "\n"
        "movs  r7, #4                            \n"
        "1:                                      \n"
        "ldmia r0!, {r2-r3}                      \n"
        "stmia r1!, {r2-r3}                      \n"
        "subs  r7, #1                            \n"
        "bne   1b                                \n"
        "ldr   r1, =" ASM_STRINGIFY(CRASH_DUMP_BASE + CRASH_DUMP_OFFSET_FRAME_STATUS) "\n"
        "movs  r2, #1                            \n"
        "str   r2, [r1, #0]                      \n"
        "b     3f                                \n"

        /* Invalid or unsafe frame: preserve the status contract and zero it. */
        "2:                                      \n"
        "ldr   r1, =" ASM_STRINGIFY(CRASH_DUMP_BASE + CRASH_DUMP_OFFSET_FRAME) "\n"
        "movs  r2, #0                            \n"
        "mov   r3, r2                            \n"
        "movs  r7, #4                            \n"
        "4:                                      \n"
        "stmia r1!, {r2-r3}                      \n"
        "subs  r7, #1                            \n"
        "bne   4b                                \n"
        "ldr   r1, =" ASM_STRINGIFY(CRASH_DUMP_BASE + CRASH_DUMP_OFFSET_FRAME_STATUS) "\n"
        "str   r2, [r1, #0]                      \n"

        /* Switch MSP to _estack and jump to crash_dump_capture_staged. */
        "3:                                      \n"
        "ldr   r3, =" ASM_STRINGIFY(CRASH_DUMP_BASE) "\n"
        "ldr   r0, [r3, #" ASM_STRINGIFY(CRASH_DUMP_OFFSET_EXC_RETURN) "] \n"
        "ldr   r1, [r3, #" ASM_STRINGIFY(CRASH_DUMP_OFFSET_FAULT_TYPE) "] \n"
        "movs  r2, #0                            \n"
        "ldr   r3, =_estack                      \n"
        "mov   sp, r3                            \n"
        "ldr   r3, =crash_dump_capture_staged    \n"
        "bx    r3                                \n"
    );
}

#define CRASH_FAULT_HANDLER(name, fault_code)                                       \
    ATTR_WEAK ATTR_NAKED void name(void)                                            \
    {                                                                               \
        __asm__ __volatile__(                                                       \
            CPU_ASM_EXC_FRAME              /* r0 = frame, r1 = EXC_RETURN.   */     \
            "movs  r2, %0              \n" /* Pass CRASH_FAULT_* code.       */     \
            "b     crash_dump_save     \n" /* Enter the safe-stack C bridge. */     \
            : /* no outputs */                                                      \
            : "I"(fault_code));                                                     \
    }
/* clang-format on */

CRASH_FAULT_HANDLER(isr_hardfault, CRASH_FAULT_HARDFAULT)
CRASH_FAULT_HANDLER(isr_nmi, CRASH_FAULT_NMI)
