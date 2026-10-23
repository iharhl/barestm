/*
 * ARMv6-M exception entry for crash capture.
 *
 * Only the steps C cannot express live here:
 *   - isr_hardfault / isr_nmi: weak fault entries (stack may be broken).
 *   - exc_checked_entry: shared body of EXC_CHECKED_ISR (exc_isr.h).
 *   - crash_dump_save: store r4-r11, MSP and PSP, switch to the crash stack,
 *     then continue in C (crash_dump_finish in core/crash_dump.c).
 *
 * Frame validation, the frame copy and the commit are in C.
 */

#include "crash_dump.h"
#include "layout.h"

/* bootdata.h asserts the crash record is the first boot-data member. */
#define CRASH_DUMP_BASE BOOTDATA_BASE

    .syntax unified
    .thumb

/*
 * Re-usable `exc_frame` macro.
 *
 * r0 = address of the frame the CPU stacked on exception entry,
 * r1 = EXC_RETURN. Bit 2 of EXC_RETURN tells which stack it is on.
 * Use first in a handler: lr must still hold EXC_RETURN and sp must not
 * have moved. Clobbers r3.
 */
    .macro exc_frame
    mov     r1, lr
    movs    r3, #4
    tst     r3, r1
    bne     .Lpsp\@
    mrs     r0, msp
    b       .Ldone\@
.Lpsp\@:
    mrs     r0, psp
.Ldone\@:
    .endm

/*
 * func / endfunc wrap each routine below so it links like a C function
 * built with -ffunction-sections:
 *
 *   .section  Own section .text.<name> ("ax": allocated, executable), so
 *             --gc-sections drops the routine when nothing references it.
 *   .<bind>   global, or weak so the application can override it.
 *   .type     Marks the symbol as a function for the linker and debugger.
 *   .thumb_func
 *             The address gets bit 0 set when used as a value (vector table,
 *             ldr =sym). M0+ is Thumb-only: a bx to an even address faults.
 *
 *   .pool     Places the ldr =value constants right after the code: a
 *             Thumb pc-relative ldr reaches only 1020 bytes forward.
 *   .size     Symbol size for map files, nm, size reports and debuggers;
 *             without it the routine shows up as 0 bytes.
 */
    .macro func name, bind=global
    .section .text.\name, "ax", %progbits
    .\bind  \name
    .type   \name, %function
    .thumb_func
\name:
    .endm

    .macro endfunc name
    .pool
    .size   \name, . - \name
    .endm

/* HardFault / NMI: nothing is pushed, the faulting stack may be broken. */
    func    isr_hardfault, weak
    exc_frame
    movs    r2, #CRASH_FAULT_HARDFAULT
    movs    r3, #0                      /* No aux. */
    b       crash_dump_save
    endfunc isr_hardfault

    func    isr_nmi, weak
    exc_frame
    movs    r2, #CRASH_FAULT_NMI
    movs    r3, #0                      /* No aux. */
    b       crash_dump_save
    endfunc isr_nmi

/*
 * Checked ISR body. On entry r2 = service, lr = EXC_RETURN, sp = entry sp.
 * The service returns 0 to resume, or a nonzero reason: the crash then
 * records the active exception number (IPSR) with the reason in aux.
 * r4-r11 survive the call (AAPCS), and sp is back at its entry value
 * before the capture, so the record matches a HardFault capture of the
 * interrupted code.
 */
    func    exc_checked_entry
    push    {r4, lr}                    /* Keep EXC_RETURN; SP stays 8-aligned. */
    blx     r2
    pop     {r4}
    pop     {r1}
    mov     lr, r1                      /* EXC_RETURN; sp is back at entry. */
    cmp     r0, #0
    bne     .Lcrash
    bx      lr                          /* Resume the interrupted code. */
.Lcrash:
    mov     r2, r0                      /* Keep the reason; exc_frame uses r0, r1, r3. */
    exc_frame
    mov     r3, r2                      /* aux = reason. */
    mrs     r2, ipsr                    /* fault_type = exception number. */
    b       crash_dump_save
    endfunc exc_checked_entry

/*
 * void crash_dump_save(const uint32_t *frame, uint32_t exc_return,
 *                      uint32_t fault_type, uint32_t aux)
 *
 * Neither trusts nor uses the current stack. r0-r2 pass through unchanged;
 * aux rides in ip while r3 addresses the record. Masks interrupts first:
 * no handler may run on the small crash stack (system_halt/system_reset
 * keep them masked).
 */
#if CRASH_DUMP_OFFSET_MSP != CRASH_DUMP_OFFSET_CALLEE + 32 || \
    CRASH_DUMP_OFFSET_PSP != CRASH_DUMP_OFFSET_MSP + 4
#error "crash_dump_save stores r4-r11, msp, psp as one run"
#endif

    func    crash_dump_save
    cpsid   i                           /* Nothing preempts the capture. */
    mov     r12, r3                     /* Park aux; r3 = record pointer. */
    ldr     r3, =CRASH_DUMP_BASE
    str     r3, [r3, #0]                /* Invalidate magic (base != MAGIC). */
    adds    r3, #CRASH_DUMP_OFFSET_CALLEE
    stmia   r3!, {r4-r7}                /* callee[0..3] = r4-r7. */
    mov     r4, r8                      /* stmia takes r0-r7 only. */
    mov     r5, r9
    mov     r6, r10
    mov     r7, r11
    stmia   r3!, {r4-r7}                /* callee[4..7] = r8-r11. */
    mrs     r4, msp
    mrs     r5, psp
    stmia   r3!, {r4-r5}                /* msp, psp as on entry. */
    mov     r3, r12                     /* r0-r3 = C arguments again. */
    ldr     r4, =crash_dump_stack + CRASH_STACK_SIZE
    mov     sp, r4                      /* Active sp (MSP or task PSP). */
    ldr     r4, =crash_dump_finish
    bx      r4                          /* Never returns. */
    endfunc crash_dump_save
