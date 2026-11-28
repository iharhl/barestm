#ifndef BOOTDATA_H
#define BOOTDATA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "compiler.h"
#include "crash_dump.h"
#include "layout.h"

/*
 * Boot data: the BOOTDATA_SIZE region at the SRAM base. The C runtime never
 * initializes it, so it survives resets and the bootloader handoff, and lets
 * one image pass information to the next:
 *   - crash:       last crash record (crash_dump.h)
 *   - iap_request: firmware asks the bootloader for the UART update loop
 *   - reset_cause: RESET_CAUSE_* bits of the last hardware reset
 */

/* 0x31504149 = ASCII "IAP1" as a little-endian word (sticky IAP request). */
#define BOOTDATA_IAP_MAGIC 0x31504149U

/*
 * Portable reset-cause bits, recorded once per hardware reset.
 * Several bits can be set together.
 *
 * NRST is bidirectional on STM32: internal resets (SW, IWDG, WWDG, LPWR)
 * also pulse the pin, which sets PIN as well. Only PIN with no other cause
 * means an external reset (button or debugger). Exception: with the
 * NRST_MODE option byte set to input-only or GPIO, no pulse is driven.
 */
#define RESET_CAUSE_POR    (1U << 0) /* power-on / power-down (SRAM lost) */
#define RESET_CAUSE_BOR    (1U << 1) /* brownout */
#define RESET_CAUSE_PIN    (1U << 2) /* NRST pin */
#define RESET_CAUSE_SW     (1U << 3) /* system_reset() / SYSRESETREQ */
#define RESET_CAUSE_IWDG   (1U << 4) /* independent watchdog timeout */
#define RESET_CAUSE_WWDG   (1U << 5) /* window watchdog timeout or early feed */
#define RESET_CAUSE_LPWR   (1U << 6) /* illegal low-power mode entry */
#define RESET_CAUSE_OBL    (1U << 7) /* option-byte loader */

typedef struct {
    crash_dump_t crash;   /* CRASH_DUMP_MAGIC when a record is committed */
    uint32_t iap_request; /* BOOTDATA_IAP_MAGIC or 0                     */
    uint32_t reset_cause; /* RESET_CAUSE_* of the last reset             */
} bootdata_t;

_Static_assert(sizeof(bootdata_t) == BOOTDATA_SIZE,
               "bootdata_t must occupy the complete reserved region");
_Static_assert(offsetof(bootdata_t, crash) == 0U,
               "crash entry assembly addresses the record at BOOTDATA_BASE");

#define BOOTDATA ((volatile bootdata_t *)BOOTDATA_BASE)

/*
 * Called by isr_reset before the C runtime. If the device reports reset
 * flags, store them and clear them. After a power-on reset SRAM is
 * undefined, so the crash record and IAP request are invalidated too.
 */
void bootdata_init(void);

/* RESET_CAUSE_* bits of the last hardware reset. */
uint32_t bootdata_reset_cause(void);

/* Firmware: request IAP and reset the system into the bootloader. */
void bootdata_iap_enter(void) ATTR_NORETURN;

/*
 * Bootloader: returns true if the firmware requested IAP before resetting.
 * The request is cleared in the same call, so the next reset boots
 * normally instead of re-entering IAP.
 */
bool bootdata_iap_consume(void);

#endif /* BOOTDATA_H */
