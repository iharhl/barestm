/*
 * Cortex-M0+ context switch for barestm::rtos_preempt.
 *
 * Kept next to the RTOS rather than in device/arch/: it depends on the kernel's
 * TCB layout (saved PSP at offset 0, see rtos_task.h) and g_rtos_current.
 */

/* Privileged Thread mode, PSP, no FPU state. */
#define RTOS_EXC_RETURN_PSP 0xFFFFFFFD

    .syntax unified
    .thumb

/*
 * PendSV context switch with IRQs masked (M0+ has no BASEPRI, so SysTick /
 * device IRQs could otherwise corrupt rtos_sched_next).
 *
 * - Save r4-r11 of the outgoing task on its PSP.
 * - Set MSP to _estack to discard the reset/main call chain; the kernel
 *   never returns to main() after rtos_start().
 * - Pick the next TCB, restore its r4-r11 + exception frame, set PSP.
 * - Return with EXC_RETURN in RTOS_EXC_RETURN_PSP (privileged Thread, PSP).
 */
    .section .text.isr_pendsv, "ax", %progbits
    .global isr_pendsv
    .type   isr_pendsv, %function
    .thumb_func
isr_pendsv:
    cpsid   i
    ldr     r1, =g_rtos_current
    ldr     r2, [r1]
    cmp     r2, #0
    beq     1f                          /* First switch: nothing to save. */
    mrs     r0, psp
    movs    r3, #32
    subs    r0, r0, r3
    str     r0, [r2]                    /* tcb->sp */
    stmia   r0!, {r4-r7}
    mov     r4, r8
    mov     r5, r9
    mov     r6, r10
    mov     r7, r11
    stmia   r0!, {r4-r7}
1:
    ldr     r3, =_estack
    msr     msp, r3
    bl      rtos_sched_next             /* r0 = next TCB */
    ldr     r0, [r0]                    /* tcb->sp */
    movs    r3, #16
    adds    r0, r0, r3
    ldmia   r0!, {r4-r7}                /* r8-r11 from the upper half */
    mov     r8, r4
    mov     r9, r5
    mov     r10, r6
    mov     r11, r7
    movs    r3, #32
    subs    r0, r0, r3
    ldmia   r0!, {r4-r7}
    movs    r3, #16
    adds    r0, r0, r3                  /* Past r4-r11: the exception frame. */
    msr     psp, r0
    cpsie   i
    ldr     r0, =RTOS_EXC_RETURN_PSP
    mov     lr, r0
    bx      lr
    .pool
    .size   isr_pendsv, . - isr_pendsv
