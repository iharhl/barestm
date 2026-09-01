#ifndef CRASH_DUMP_H
#define CRASH_DUMP_H

#include <stddef.h>
#include <stdint.h>

#include "layout.h"

/*
 * Crash-capture record: one fixed 64-byte record at the bottom of SRAM.
 */

#define CRASH_DUMP_FRAME_SIZE    32U

/* 0x31504D44 = ASCII "DMP1" as a little-endian 32-bit value. */
#define CRASH_DUMP_MAGIC         0x31504D44U

/* 0x31504149 = ASCII "IAP1" - sticky IAP request. */
#define IAP_REQUEST_MAGIC        0x31504149U

/* fault_type values written by the capture entry points. */
#define CRASH_FAULT_HARDFAULT    1U
#define CRASH_FAULT_NMI          2U
#define CRASH_FAULT_DEADLINE     3U

/* Values in the spare frame-status word. */
#define CRASH_DUMP_FRAME_INVALID 0U
#define CRASH_DUMP_FRAME_VALID   1U

typedef struct {
    uint32_t magic;        /* validity/commit marker          */
    uint32_t timestamp;    /* 0 until a time source exists    */
    uint32_t fault_type;   /* CRASH_FAULT_*                   */
    uint32_t exc_return;   /* EXC_RETURN                      */
    uint32_t fault_sp;     /* stacked frame base              */
    uint32_t frame[8];     /* r0,r1,r2,r3,r12,lr,pc,xpsr      */
    uint32_t frame_status; /* CRASH_DUMP_FRAME_*              */
    uint32_t iap_request;  /* IAP_REQUEST_MAGIC or 0          */
    uint32_t aux;          /* 0, or missed TCB on deadline miss */
} crash_dump_t;

_Static_assert(sizeof(crash_dump_t) == CRASH_DUMP_SIZE,
               "crash_dump_t must occupy the complete reserved region");

/* Guard for host tests that return from the stubbed functions */
#ifndef CRASH_DUMP_NORETURN
#define CRASH_DUMP_NORETURN __attribute__((__noreturn__))
#endif

void crash_dump_capture(const uint32_t *frame,
                        uint32_t exc_return,
                        uint32_t fault_type,
                        uint32_t aux) CRASH_DUMP_NORETURN;

/* Committed dump is present at CRASH_DUMP_BASE. */
int crash_dump_present(void);

/*
 * Invalidate the dump so a subsequent reset does not report it again.
 * The captured fields remain readable; only the magic is cleared.
 */
void crash_dump_clear(void);

int crash_dump_iap_requested(void);
void crash_dump_clear_iap_request(void);

/* Reqeust IAP and reset the system. */
void crash_dump_request_iap(void) CRASH_DUMP_NORETURN;

#if CRASH_DUMP_UART_ENABLE
/* Transmit one complete record. */
int crash_dump_uart_report(const volatile crash_dump_t *dump);
#endif

static inline int crash_dump_frame_address_valid(uintptr_t frame_address)
{
    return (frame_address & 0x07U) == 0U && frame_address >= CRASH_DUMP_END &&
           frame_address <= CRASH_DUMP_RAM_END - CRASH_DUMP_FRAME_SIZE;
}

#endif /* CRASH_DUMP_H */
