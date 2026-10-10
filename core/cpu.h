#ifndef CPU_H
#define CPU_H

#include <stdint.h>

/*
 * Thin wrappers over single Cortex-M instructions.
 *
 * Each helper inlines to exactly one instruction (cpu_set_control adds the
 * required isb), so they cost the same as hand-written asm and are safe in
 * ISRs and startup code. For critical sections use interrupts.h
 * (irq_save / irq_restore), which builds on these.
 */

/*
 * One cycle of no-op.
 */
__attribute__((always_inline)) static inline void cpu_nop(void)
{
    __asm__ volatile("nop");
}

/*
 * Wait For Interrupt: enter sleep until an interrupt becomes pending.
 *
 * Wakes on any pending interrupt even while PRIMASK masks it. In that case
 * execution continues after wfi without entering the handler.
 * Also returns on debug events.
 */
__attribute__((always_inline)) static inline void cpu_wfi(void)
{
    __asm__ volatile("wfi" ::: "memory");
}

/*
 * Wait For Event: if the event latch is set, clear it and return
 * immediately; otherwise sleep until an event arrives (cpu_sev, an
 * interrupt, or a pending IRQ when SCR.SEVONPEND is set).
 */
__attribute__((always_inline)) static inline void cpu_wfe(void)
{
    __asm__ volatile("wfe" ::: "memory");
}

/*
 * Send Event: set the event latch. On a single core it makes the
 * next cpu_wfe return immediately.
 */
__attribute__((always_inline)) static inline void cpu_sev(void)
{
    __asm__ volatile("sev" ::: "memory");
}

/*
 * Data Memory Barrier: observe every explicit memory access before the dmb.
 * Does not wait for completion and does not stall non-memory instructions.
 */
__attribute__((always_inline)) static inline void cpu_dmb(void)
{
    __asm__ volatile("dmb" ::: "memory");
}

/*
 * Data Synchronization Barrier: stall until every memory access before the
 * dsb has completed (including buffered writes to peripherals).
 */
__attribute__((always_inline)) static inline void cpu_dsb(void)
{
    __asm__ volatile("dsb" ::: "memory");
}

/*
 * Instruction Synchronization Barrier: flush the pipeline so instructions
 * after the isb are fetched and executed in the new context.
 */
__attribute__((always_inline)) static inline void cpu_isb(void)
{
    __asm__ volatile("isb" ::: "memory");
}

/*
 * Software breakpoint: halts the core when a debugger is attached.
 *
 * Without a debugger on ARMv6-M this escalates to HardFault. The CPU
 * cannot read DHCSR to check for a debugger.
 */
__attribute__((always_inline)) static inline void cpu_bkpt(void)
{
    __asm__ volatile("bkpt #0" ::: "memory");
}

/*
 * Reads the current global interrupt mask state (PRIMASK). Primarily
 * used to save the interrupt status before entering a critical section,
 * allowing it to be restored later.
 *
 * Returns 1 when interrupts are masked, 0 when enabled.
 */
__attribute__((always_inline)) static inline uint32_t cpu_get_primask(void)
{
    uint32_t primask;

    __asm__ volatile("mrs %0, primask" : "=r"(primask)::"memory");
    return primask;
}

/*
 * Directly sets or clears the global interrupt mask (PRIMASK)
 * (1 = mask, 0 = unmask). NMI and HardFault remain unmasked.
 * Primarily used to restored the saved interrupt status after
 * exiting a critical section.
 */
__attribute__((always_inline)) static inline void cpu_set_primask(
    uint32_t primask)
{
    __asm__ volatile("msr primask, %0" ::"r"(primask) : "memory");
}

/*
 * IPSR: number of the exception currently being handled.
 *
 * Return 0 when in Thread mode (no active exception/interrupt).
 */
__attribute__((always_inline)) static inline uint32_t cpu_get_ipsr(void)
{
    uint32_t ipsr;

    __asm__ volatile("mrs %0, ipsr" : "=r"(ipsr));
    return ipsr;
}

/*
 * CONTROL register:
 *   bit 0 nPRIV - 1 = unprivileged Thread mode (ignored on cores without
 *                 the unprivileged extension, such as many M0+ builds)
 *   bit 1 SPSEL - 1 = Thread mode uses PSP, 0 = MSP. Handler mode always
 *                 uses MSP regardless of this bit.
 */
__attribute__((always_inline)) static inline uint32_t cpu_get_control(void)
{
    uint32_t control;

    __asm__ volatile("mrs %0, control" : "=r"(control));
    return control;
}

/*
 * Write CONTROL and issue the isb the architecture requires so later
 * instructions use the new stack pointer/privilege level.
 *
 * Switching SPSEL changes which stack the current function is on; only do
 * it when the new stack pointer is already valid for the code that follows.
 */
__attribute__((always_inline)) static inline void cpu_set_control(
    uint32_t control)
{
    __asm__ volatile("msr control, %0\n\t"
                     "isb" ::"r"(control)
                     : "memory");
}

/*
 * Main Stack Pointer: used in Handler mode and in Thread mode when
 * CONTROL.SPSEL is 0 (the default after reset).
 */
__attribute__((always_inline)) static inline uint32_t cpu_get_msp(void)
{
    uint32_t msp;

    __asm__ volatile("mrs %0, msp" : "=r"(msp));
    return msp;
}

/*
 * Only safe when the caller is not running on MSP (or never returns and
 * touches no stack afterwards).
 */
__attribute__((always_inline)) static inline void cpu_set_msp(uint32_t msp)
{
    __asm__ volatile("msr msp, %0" ::"r"(msp) : "memory");
}

/*
 * Process Stack Pointer: used in Thread mode when CONTROL.SPSEL is 1
 * (RTOS tasks). Reading it from a handler gives the interrupted task's
 * stack, which is where its exception frame was stacked.
 */
__attribute__((always_inline)) static inline uint32_t cpu_get_psp(void)
{
    uint32_t psp;

    __asm__ volatile("mrs %0, psp" : "=r"(psp));
    return psp;
}

/*
 * Set PSP, e.g. to a task's initial stack before switching Thread mode to
 * it. Same caveat as cpu_set_msp when Thread mode is already on PSP.
 */
__attribute__((always_inline)) static inline void cpu_set_psp(uint32_t psp)
{
    __asm__ volatile("msr psp, %0" ::"r"(psp) : "memory");
}

#endif /* CPU_H */
