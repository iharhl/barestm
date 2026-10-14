#ifndef CRASH_DUMP_H
#define CRASH_DUMP_H

#include <stddef.h>
#include <stdint.h>

#include "compiler.h"
#include "layout.h"

/*
 * Crash-capture record: one fixed 128-byte record at the bottom of SRAM.
 */

#define CRASH_DUMP_FRAME_SIZE          32U
#define CRASH_DUMP_CPU_WORDS           10U /* r4-r11, msp, psp */

/* Integer offsets for the naked entry path. */
#define CRASH_DUMP_OFFSET_FAULT_TYPE   8
#define CRASH_DUMP_OFFSET_EXC_RETURN   12
#define CRASH_DUMP_OFFSET_FAULT_SP     16
#define CRASH_DUMP_OFFSET_FRAME        20
#define CRASH_DUMP_OFFSET_FRAME_STATUS 52
#define CRASH_DUMP_OFFSET_CALLEE       80
#define CRASH_DUMP_OFFSET_MSP          112
#define CRASH_DUMP_OFFSET_PSP          116

/* 0x31504D44 = ASCII "DMP1" as a little-endian. */
#define CRASH_DUMP_MAGIC               0x31504D44U

/* 0x31504149 = ASCII "IAP1" as a little-endian (sticky IAP request). */
#define IAP_REQUEST_MAGIC              0x31504149U

/*
 * fault_type values written by the capture entry points.
 * Exception-sourced faults carry the CPU exception number.
 * Software-detected crashes start at CRASH_FAULT_SW_BASE.
 * 0 = none.
 */
typedef enum {
    CRASH_FAULT_NONE      = 0,
    CRASH_FAULT_NMI       = 2,
    CRASH_FAULT_HARDFAULT = 3,
    CRASH_FAULT_WWDG_EWI  = 16,
    CRASH_FAULT_SW_BASE   = 0x100,
    CRASH_FAULT_WDG       = CRASH_FAULT_SW_BASE,
} crash_fault_t;

/*
 * Portable reset-cause bits, recorded once per hardware reset.
 * Several bits can be set together.
 * NRST is bidirectional on STM32: internal resets (SW, IWDG, WWDG, LPWR)
 * also pulse the pin, which sets PIN as well. Only PIN with no other cause
 * means an external reset (button or debugger). Exception: with the
 * NRST_MODE option byte set to input-only or GPIO, no pulse is driven.
 */
#define RESET_CAUSE_POR  (1U << 0) /* power-on / power-down (SRAM lost) */
#define RESET_CAUSE_BOR  (1U << 1) /* brownout */
#define RESET_CAUSE_PIN  (1U << 2) /* NRST pin */
#define RESET_CAUSE_SW   (1U << 3) /* system_reset() / SYSRESETREQ */
#define RESET_CAUSE_IWDG (1U << 4) /* independent watchdog timeout */
#define RESET_CAUSE_WWDG (1U << 5) /* window watchdog timeout or early feed */
#define RESET_CAUSE_LPWR (1U << 6) /* illegal low-power mode entry */
#define RESET_CAUSE_OBL  (1U << 7) /* option-byte loader */

/* Values in the spare frame-status word. */
#define CRASH_DUMP_FRAME_INVALID 0U
#define CRASH_DUMP_FRAME_VALID   1U

typedef struct {
    uint32_t magic;        /* validity/commit marker            */
    uint32_t timestamp;    /* 0 until a time source exists      */
    uint32_t fault_type;   /* CRASH_FAULT_*                     */
    uint32_t exc_return;   /* EXC_RETURN                        */
    uint32_t fault_sp;     /* stacked frame base                */
    uint32_t frame[8];     /* r0,r1,r2,r3,r12,lr,pc,xpsr        */
    uint32_t frame_status; /* CRASH_DUMP_FRAME_*                */
    uint32_t iap_request;  /* IAP_REQUEST_MAGIC or 0            */
    uint32_t aux;          /* 0, or TCB on RTOS watchdog expiry */
    uint32_t cfsr;         /* v7-M/v8-M Mainline CFSR; else 0   */
    uint32_t hfsr;         /* v7-M/v8-M Mainline HFSR; else 0   */
    uint32_t mmfar;        /* v7-M/v8-M Mainline MMFAR; else 0  */
    uint32_t bfar;         /* v7-M/v8-M Mainline BFAR; else 0   */
    uint32_t callee[8];    /* r4-r11 at fault entry             */
    uint32_t msp;          /* MSP before safe-stack switch      */
    uint32_t psp;          /* PSP at fault entry                */
    uint32_t icsr;         /* SCB ICSR                          */
    uint32_t reset_cause;  /* RESET_CAUSE_* of the last reset   */
} crash_dump_t;

_Static_assert(sizeof(crash_dump_t) == CRASH_DUMP_SIZE,
               "crash_dump_t must occupy the complete reserved region");
_Static_assert(offsetof(crash_dump_t, fault_type) ==
                   CRASH_DUMP_OFFSET_FAULT_TYPE,
               "fault_type offset must match crash entry assembly");
_Static_assert(offsetof(crash_dump_t, exc_return) ==
                   CRASH_DUMP_OFFSET_EXC_RETURN,
               "exc_return offset must match crash entry assembly");
_Static_assert(offsetof(crash_dump_t, fault_sp) == CRASH_DUMP_OFFSET_FAULT_SP,
               "fault_sp offset must match crash entry assembly");
_Static_assert(offsetof(crash_dump_t, frame) == CRASH_DUMP_OFFSET_FRAME,
               "frame offset must match crash entry assembly");
_Static_assert(offsetof(crash_dump_t, frame_status) ==
                   CRASH_DUMP_OFFSET_FRAME_STATUS,
               "frame_status offset must match crash entry assembly");
_Static_assert(offsetof(crash_dump_t, callee) == CRASH_DUMP_OFFSET_CALLEE,
               "callee offset must match crash entry assembly");
_Static_assert(offsetof(crash_dump_t, msp) == CRASH_DUMP_OFFSET_MSP,
               "msp offset must match crash entry assembly");
_Static_assert(offsetof(crash_dump_t, psp) == CRASH_DUMP_OFFSET_PSP,
               "psp offset must match crash entry assembly");

/*
 * Record a crash from ordinary code, then halt/reset.
 * Use for software-detected failures (e.g. RTOS watchdog expiry, failed
 * invariants) where the caller still runs on a healthy stack.
 * frame and cpu are optional (0 if not available).
 * Not suitable from a real fault handler, use the fault-entry path instead.
 */
void crash_dump_capture(const uint32_t *frame,
                        uint32_t exc_return,
                        uint32_t fault_type,
                        uint32_t aux,
                        const uint32_t *cpu) ATTR_NORETURN;

/*
 * Internal: final commit step shared by crash_dump_capture() and the
 * HardFault/NMI entry path. Not for application use.
 * Assumes the frame and register fields of the dump are already filled in.
 * Otherwise stale data from a previous dump would be committed as valid.
 */
void crash_dump_capture_staged(uint32_t exc_return,
                               uint32_t fault_type,
                               uint32_t aux) ATTR_NORETURN;

/* Committed dump is present at CRASH_DUMP_BASE. */
int crash_dump_present(void);

/*
 * Invalidate the dump so a subsequent reset does not report it again.
 * The captured fields remain readable; only the magic is cleared.
 */
void crash_dump_clear(void);

/*
 * Bootloader check: the application asked for IAP before resetting.
 * Independent of crash dump validity.
 */
int crash_dump_iap_requested(void);

/*
 * Bootloader consumes the request once acted on, so the next reset
 * boots normally instead of re-entering IAP.
 */
void crash_dump_clear_iap_request(void);

/* Reqeust IAP and reset the system. */
void crash_dump_request_iap(void) ATTR_NORETURN;

/*
 * Call before the C runtime. If the device reports reset flags, store
 * them in crash dump region and clear them. Also invalidates the dump
 * and IAP request after power-on reset as SRAM is undefined.
 */
void crash_dump_record_reset_cause(void);

/* RESET_CAUSE_* bits of the last hardware reset. */
uint32_t crash_dump_reset_cause(void);

#ifdef CRASH_DUMP_UART_ENABLED
/* Transmit one complete record over UART. */
int crash_dump_uart_report(const volatile crash_dump_t *dump);
#endif

#endif /* CRASH_DUMP_H */
