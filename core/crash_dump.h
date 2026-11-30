#ifndef CRASH_DUMP_H
#define CRASH_DUMP_H

/**
 * @file
 * @brief Crash-capture record.
 *
 * It lives in the retained boot-data region at the bottom of SRAM
 * (bootdata.h), so it survives the reset that follows.
 *
 * The constants below are shared with the entry asm
 * (device/arch/<arch>/exc_entry.S); everything C-only is behind
 * __ASSEMBLER__.
 */

/**
 * @brief Basic exception frame stacked by the CPU: r0-r3, r12, lr, pc,
 * xpsr.
 */
#define CRASH_DUMP_FRAME_SIZE 32U

/**
 * @internal
 * @brief Dedicated stack for the naked entry path.
 *
 * The capture runs here instead of on the faulting stack, so it can never
 * overwrite the frame it copies. Covers the capture, the optional UART report
 * and the halt.
 */
#ifdef CRASH_DUMP_UART_ENABLED
#define CRASH_STACK_SIZE 192U
#else
#define CRASH_STACK_SIZE 128U
#endif

/**
 * @internal
 * @name Record offsets
 * Integer offsets for the naked entry path.
 * @{
 */
#define CRASH_DUMP_OFFSET_CALLEE 76
#define CRASH_DUMP_OFFSET_MSP    108
#define CRASH_DUMP_OFFSET_PSP    112
/** @} */

/** @brief 0x31504D44 = ASCII "DMP1" as a little-endian word. */
#define CRASH_DUMP_MAGIC         0x31504D44U

/**
 * @name Fault types
 * fault_type values written by the capture entry points.
 *
 * Below (<) CRASH_FAULT_SW_BASE: the CPU exception number (IPSR, 9 bits).
 * isr_default and checked ISRs (exc_isr.h) record IPSR, so an IRQ crash
 * is CRASH_FAULT_IRQ_BASE + IRQn.
 * From CRASH_FAULT_SW_BASE: software-detected crashes.
 * @{
 */
#define CRASH_FAULT_NONE         0U
#define CRASH_FAULT_NMI          2U
#define CRASH_FAULT_HARDFAULT    3U
/** Exception number of IRQ 0 on ARMv6-M/v7-M/v8-M. */
#define CRASH_FAULT_IRQ_BASE     16U
/** Fault number for custom software faults. */
#define CRASH_FAULT_SW_BASE      0x200U
/** aux = task TCB */
#define CRASH_FAULT_RTOS_WDG     (CRASH_FAULT_SW_BASE + 0U)
/** aux = caller PC */
#define CRASH_FAULT_PANIC        (CRASH_FAULT_SW_BASE + 1U)
/** aux = task TCB */
#define CRASH_FAULT_RTOS_STACK   (CRASH_FAULT_SW_BASE + 2U)
/** @} */

/**
 * @name Frame status
 * Values in the spare frame-status word.
 * @{
 */
#define CRASH_DUMP_FRAME_INVALID 0U
#define CRASH_DUMP_FRAME_VALID   1U
/** @} */

/**
 * @brief Whether record holds fault status registers.
 *
 * CFSR, HFSR, MMFAR and BFAR exist on v7-M / v8-M Mainline only. Elsewhere
 * their record words stay 0 and the UART report omits them.
 */
#if defined(__ARM_ARCH_7M__) || defined(__ARM_ARCH_7EM__) || \
    defined(__ARM_ARCH_8M_MAIN__) || defined(__ARM_ARCH_8_1M_MAIN__)
#define CRASH_DUMP_HAS_FAULT_STATUS 1
#else
#define CRASH_DUMP_HAS_FAULT_STATUS 0
#endif

#ifndef __ASSEMBLER__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "compiler.h"

/** @brief Crash record. */
typedef struct {
    uint32_t magic;        /**< validity/commit marker            */
    uint32_t timestamp;    /**< time of crash                     */
    uint32_t fault_type;   /**< CRASH_FAULT_*                     */
    uint32_t exc_return;   /**< EXC_RETURN                        */
    uint32_t fault_sp;     /**< stacked frame base                */
    uint32_t frame[8];     /**< r0,r1,r2,r3,r12,lr,pc,xpsr        */
    uint32_t frame_status; /**< CRASH_DUMP_FRAME_*                */
    uint32_t aux;          /**< additional context, else 0        */
    uint32_t cfsr;         /**< v7-M/v8-M Mainline CFSR; else 0   */
    uint32_t hfsr;         /**< v7-M/v8-M Mainline HFSR; else 0   */
    uint32_t mmfar;        /**< Mainline MMFAR, if MMARVALID      */
    uint32_t bfar;         /**< Mainline BFAR, if BFARVALID       */
    uint32_t callee[8];    /**< r4-r11 at fault entry             */
    uint32_t msp;          /**< MSP before safe-stack switch      */
    uint32_t psp;          /**< PSP at fault entry                */
    uint32_t icsr;         /**< SCB ICSR                          */
} crash_dump_t;

_Static_assert(sizeof(crash_dump_t) == 30U * sizeof(uint32_t),
               "crash_dump_t must be 30 words");
_Static_assert(offsetof(crash_dump_t, callee) == CRASH_DUMP_OFFSET_CALLEE,
               "callee offset must match crash entry assembly");
_Static_assert(offsetof(crash_dump_t, msp) == CRASH_DUMP_OFFSET_MSP,
               "msp offset must match crash entry assembly");
_Static_assert(offsetof(crash_dump_t, psp) == CRASH_DUMP_OFFSET_PSP,
               "psp offset must match crash entry assembly");
_Static_assert((CRASH_STACK_SIZE % 8U) == 0U,
               "crash stack must keep 8-byte alignment");

/**
 * @internal
 * @brief Naked capture entry (exc_entry.S) shared by the fault handlers,
 * isr_default, checked ISRs (exc_isr.h), system_panic() and
 * crash_dump_capture(). Applications call crash_dump_capture() instead.
 *
 * Stores r4-r11, MSP and PSP as they are on entry, switches to
 * crash_dump_stack, then continues in the C half in crash_dump.c.
 *
 * @param frame      Stacked exception frame, 0 if not available.
 * @param exc_return EXC_RETURN of the fault, 0 for a software crash.
 * @param fault_type One of the CRASH_FAULT_* values.
 * @param aux        Additional context, else 0.
 */
void crash_dump_save(const uint32_t *frame,
                     uint32_t exc_return,
                     uint32_t fault_type,
                     uint32_t aux) ATTR_NORETURN;

/**
 * @brief Record a software-detected crash, then halt.
 *
 * For failures found by code (e.g. RTOS watchdog expiry), from thread or
 * handler mode. Records the caller's r4-r11, MSP and PSP; no stacked frame.
 *
 * @param fault_type One of the CRASH_FAULT_* values.
 * @param aux        Additional context, else 0.
 */
static ATTR_INLINE ATTR_NORETURN void crash_dump_capture(uint32_t fault_type,
                                                         uint32_t aux)
{
    crash_dump_save(0, 0U, fault_type, aux);
}

/**
 * @brief Time for the record's timestamp. The weak default returns 0.
 *
 * Override it with a clock read, e.g. rtos_tick_count().
 *
 * @note Runs inside the fault handler, so it must only read - blocking,
 *       RTOS calls, anything that can panic or fault is not allowed.
 *
 * @return Current time in the application's unit.
 */
uint32_t crash_dump_timestamp_cb(void);

/** @brief Returns true if a committed crash record is present. */
bool crash_dump_present(void);

/**
 * @brief Invalidate the dump so a subsequent reset does not report it again.
 *
 * The captured fields remain readable; only the magic is cleared.
 */
void crash_dump_clear(void);

#ifdef CRASH_DUMP_UART_ENABLED
/**
 * @brief Transmit one complete record, plus the reset cause, on the console
 * the image started.
 *
 * @param dump        Record to send.
 * @param reset_cause RESET_CAUSE_* bits to report with it.
 *
 * @retval true  Sent.
 * @retval false A write timed out. Without a running console the first write
 *               times out, so the record stays in boot data for the
 *               bootloader.
 */
bool crash_dump_uart_report(const volatile crash_dump_t *dump,
                            uint32_t reset_cause);
#endif

#endif /* __ASSEMBLER__ */

#endif /* CRASH_DUMP_H */
