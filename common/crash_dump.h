#ifndef CRASH_DUMP_H
#define CRASH_DUMP_H

#include <stddef.h>
#include <stdint.h>

#include "layout.h"

/*
 * Crash-capture record: one fixed 64-byte record at the bottom of SRAM.
 */
 
#define CRASH_DUMP_FRAME_SIZE 32U

/* 0x31504D44 = ASCII "DMP1" as a little-endian 32-bit value. */
#define CRASH_DUMP_MAGIC   0x31504D44U

/* fault_type values written by the capture entry points. */
#define CRASH_FAULT_HARDFAULT 1U
#define CRASH_FAULT_NMI       2U

/* Values in the spare frame-status word. */
#define CRASH_DUMP_FRAME_INVALID 0U
#define CRASH_DUMP_FRAME_VALID   1U

typedef struct {
    uint32_t magic;          /* validity/commit marker          */
    uint32_t timestamp;      /* 0 until a time source exists    */
    uint32_t fault_type;     /* CRASH_FAULT_*                   */
    uint32_t exc_return;     /* EXC_RETURN                      */
    uint32_t fault_sp;       /* stacked frame base              */
    uint32_t frame[8];       /* r0,r1,r2,r3,r12,lr,pc,xpsr      */
    uint32_t frame_status;   /* CRASH_DUMP_FRAME_*              */
    uint32_t reserved[2];    /* reserved (=0)                   */
} crash_dump_t;

_Static_assert(sizeof(crash_dump_t) == CRASH_DUMP_SIZE,
               "crash_dump_t must occupy the complete reserved region");

/* Committed dump is present at CRASH_DUMP_BASE. */
int crash_dump_present(void);

/*
 * Invalidate the dump so a subsequent reset does not report it again.
 * The captured fields remain readable; only the magic is cleared.
 */
void crash_dump_clear(void);

#if STM32C011_CRASH_DUMP_UART_ENABLE
/* Transmit one complete record. */
int crash_dump_uart_report(const volatile crash_dump_t *dump);
#endif

static inline int crash_dump_frame_address_valid(uint32_t frame_address)
{
    return (frame_address & 0x07U) == 0U &&
           frame_address >= CRASH_DUMP_END &&
           frame_address <= CRASH_DUMP_RAM_END - CRASH_DUMP_FRAME_SIZE;
}

#endif /* CRASH_DUMP_H */
