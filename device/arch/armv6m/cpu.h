#ifndef CPU_H
#define CPU_H

#include <stdint.h>

#include "compiler.h"

/**
 * @file
 * @brief ARMv6-M (Cortex-M0/M0+) CPU access.
 *
 * Thin wrappers over Cortex-M instructions.
 * For critical sections use interrupts.h
 */

/** @brief One cycle of no-op. */
static ATTR_INLINE void cpu_nop(void)
{
    __asm__ volatile("nop");
}

/**
 * @brief Wait For Interrupt: enter sleep until an interrupt becomes pending.
 *
 * Wakes on any pending interrupt even while PRIMASK masks it. In that case
 * execution continues after wfi without entering the handler.
 * Also returns on debug events.
 */
static ATTR_INLINE void cpu_wfi(void)
{
    __asm__ volatile("wfi" ::: "memory");
}

/**
 * @brief Wait For Event.
 *
 * If the event latch is set, clear it and return immediately; otherwise sleep
 * until an event arrives (cpu_sev, an interrupt, or a pending IRQ when
 * SCR.SEVONPEND is set).
 */
static ATTR_INLINE void cpu_wfe(void)
{
    __asm__ volatile("wfe" ::: "memory");
}

/**
 * @brief Send Event: set the event latch.
 *
 * On a single core it makes the next cpu_wfe return immediately.
 */
static ATTR_INLINE void cpu_sev(void)
{
    __asm__ volatile("sev" ::: "memory");
}

/**
 * @brief Data Memory Barrier: observe every explicit memory access before the
 * dmb.
 *
 * Does not wait for completion and does not stall non-memory instructions.
 */
static ATTR_INLINE void cpu_dmb(void)
{
    __asm__ volatile("dmb" ::: "memory");
}

/**
 * @brief Data Synchronization Barrier: stall until every memory access before
 * the dsb has completed (including buffered writes to peripherals).
 */
static ATTR_INLINE void cpu_dsb(void)
{
    __asm__ volatile("dsb" ::: "memory");
}

/**
 * @brief Instruction Synchronization Barrier: flush the pipeline so
 * instructions after the isb are fetched and executed in the new context.
 */
static ATTR_INLINE void cpu_isb(void)
{
    __asm__ volatile("isb" ::: "memory");
}

/**
 * @brief Software breakpoint: halts the core when a debugger is attached.
 *
 * Without a debugger on ARMv6-M this escalates to HardFault. The CPU
 * cannot read DHCSR to check for a debugger.
 */
static ATTR_INLINE void cpu_bkpt(void)
{
    __asm__ volatile("bkpt #0" ::: "memory");
}

/**
 * @brief Reads the current global interrupt mask state (PRIMASK).
 *
 * Primarily used to save the interrupt status before entering a critical
 * section, allowing it to be restored later.
 *
 * @retval 1 Interrupts are masked.
 * @retval 0 Interrupts are enabled.
 */
static ATTR_INLINE uint32_t cpu_get_primask(void)
{
    uint32_t primask;

    __asm__ volatile("mrs %0, primask" : "=r"(primask)::"memory");
    return primask;
}

/**
 * @brief Directly sets or clears the global interrupt mask (PRIMASK).
 *
 * NMI and HardFault remain unmasked. Primarily used to restore the saved
 * interrupt status after exiting a critical section.
 *
 * @param primask 1 = mask, 0 = unmask.
 */
static ATTR_INLINE void cpu_set_primask(uint32_t primask)
{
    __asm__ volatile("msr primask, %0" ::"r"(primask) : "memory");
}

/**
 * @brief IPSR: number of the exception currently being handled.
 *
 * @return The exception number, or 0 in Thread mode (no active
 *         exception/interrupt).
 */
static ATTR_INLINE uint32_t cpu_get_ipsr(void)
{
    uint32_t ipsr;

    __asm__ volatile("mrs %0, ipsr" : "=r"(ipsr));
    return ipsr;
}

/**
 * @brief Read the CONTROL register.
 *
 * @return CONTROL:
 *   bit 0 nPRIV - 1 = unprivileged Thread mode (ignored on cores without
 *                 the unprivileged extension, such as many M0+ builds)
 *   bit 1 SPSEL - 1 = Thread mode uses PSP, 0 = MSP. Handler mode always
 *                 uses MSP regardless of this bit.
 */
static ATTR_INLINE uint32_t cpu_get_control(void)
{
    uint32_t control;

    __asm__ volatile("mrs %0, control" : "=r"(control));
    return control;
}

/**
 * @brief Write CONTROL and issue the isb the architecture requires so later
 * instructions use the new stack pointer/privilege level.
 *
 * Switching SPSEL changes which stack the current function is on; only do
 * it when the new stack pointer is already valid for the code that follows.
 *
 * @param control New CONTROL value (see cpu_get_control).
 */
static ATTR_INLINE void cpu_set_control(uint32_t control)
{
    /* TODO: remove? */
    __asm__ volatile("msr control, %0\n\t"
                     "isb" ::"r"(control)
                     : "memory");
}

/**
 * @brief Main Stack Pointer: used in Handler mode and in Thread mode when
 * CONTROL.SPSEL is 0 (the default after reset).
 */
static ATTR_INLINE uint32_t cpu_get_msp(void)
{
    uint32_t msp;

    __asm__ volatile("mrs %0, msp" : "=r"(msp));
    return msp;
}

/**
 * @brief Set MSP.
 *
 * Only safe when the caller is not running on MSP (or never returns and
 * touches no stack afterwards).
 *
 * @param msp New main stack pointer.
 */
static ATTR_INLINE void cpu_set_msp(uint32_t msp)
{
    __asm__ volatile("msr msp, %0" ::"r"(msp) : "memory");
}

/**
 * @brief Process Stack Pointer: used in Thread mode when CONTROL.SPSEL is 1
 * (RTOS tasks).
 *
 * Reading it from a handler gives the interrupted task's
 * stack, which is where its exception frame was stacked.
 */
static ATTR_INLINE uint32_t cpu_get_psp(void)
{
    uint32_t psp;

    __asm__ volatile("mrs %0, psp" : "=r"(psp));
    return psp;
}

/**
 * @brief Set PSP, e.g. to a task's initial stack before switching Thread mode
 * to it.
 *
 * Same caveat as cpu_set_msp when Thread mode is already on PSP.
 *
 * @param psp New process stack pointer.
 */
static ATTR_INLINE void cpu_set_psp(uint32_t psp)
{
    __asm__ volatile("msr psp, %0" ::"r"(psp) : "memory");
}

/**
 * @brief Jump to another image. Never returns.
 *
 * Implemented in enter_image.S.
 *
 * @param msp   The image's initial main stack pointer.
 * @param entry The image's reset handler address.
 *
 * @note Call with interrupts disabled and VTOR already pointing at the
 *       image's vector table.
 */
void cpu_enter_image(uint32_t msp, uint32_t entry) ATTR_NORETURN;

#endif /* CPU_H */
