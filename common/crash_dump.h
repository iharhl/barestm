#ifndef CRASH_DUMP_H
#define CRASH_DUMP_H

#include <stddef.h>
#include <stdint.h>

/*
 * Crash-capture record: one fixed 64-byte record at the bottom of SRAM.
 *
 * The region is reserved in BOTH linker scripts (their RAM regions start
 * at CRASH_DUMP_BASE + CRASH_DUMP_SIZE), so neither the bootloader's nor
 * the firmware's .data/.bss initialisation ever touches it. SRAM survives
 * reset, so a dump written by a fault handler is still intact when the
 * bootloader runs on the next reset. When UART reporting is enabled, the
 * labeled hex dump is sent and magic is cleared only after a complete
 * transmission; the payload remains available for debugger inspection. There
 * is no backtrace: the region holds one hardware exception frame with metadata.
 *
 *   SRAM layout (STM32C011, 6 KB):
 *   0x20000000 +-----------------------+
 *               | crash_dump_t (64 B)  |  never re-initialised
 *   0x20000040  +-----------------------+
 *               | .data / .bss / stack  |
 *   0x20001800  +-----------------------+
 */

#define CRASH_DUMP_BASE    0x20000000U
#define CRASH_DUMP_SIZE    64U
#define CRASH_DUMP_END     (CRASH_DUMP_BASE + CRASH_DUMP_SIZE)
#define CRASH_DUMP_FRAME_SIZE 32U
#define CRASH_DUMP_RAM_END  (CRASH_DUMP_BASE + 0x00001800U)

/* 0x31504D44 = ASCII "DMP1" as a little-endian 32-bit value. */
#define CRASH_DUMP_MAGIC   0x31504D44U

/* fault_type values written by the capture entry points. */
#define CRASH_FAULT_HARDFAULT 1U
#define CRASH_FAULT_NMI       2U

/* Values in the spare frame-status word. */
#define CRASH_DUMP_FRAME_INVALID 0U
#define CRASH_DUMP_FRAME_VALID   1U

/*
 * NOTE:
 * fault_sp points to frame[0], the lowest address of the stacked exception
 * frame after exception entry. frame[7] is stacked xPSR; bit 9 carries the
 * exception-entry stack-alignment state. Post-mortem tools reconstructing the
 * pre-fault thread SP must account for that state; it does not change where
 * the eight captured frame words are located.
 */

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

/*
 * This record persists in SRAM and is inspected using fixed byte offsets by
 * the debugger and capture code. Checks below catch accidental padding,
 * reordering, or field changes at compile time.
 */
_Static_assert(sizeof(crash_dump_t) == CRASH_DUMP_SIZE,
               "crash_dump_t must occupy the complete reserved region");
_Static_assert(offsetof(crash_dump_t, magic) == 0U,
               "crash_dump_t magic offset changed");
_Static_assert(offsetof(crash_dump_t, timestamp) == 4U,
               "crash_dump_t timestamp offset changed");
_Static_assert(offsetof(crash_dump_t, fault_type) == 8U,
               "crash_dump_t fault type offset changed");
_Static_assert(offsetof(crash_dump_t, exc_return) == 12U,
               "crash_dump_t EXC_RETURN offset changed");
_Static_assert(offsetof(crash_dump_t, fault_sp) == 16U,
               "crash_dump_t fault SP offset changed");
_Static_assert(offsetof(crash_dump_t, frame) == 20U,
               "crash_dump_t frame offset changed");
_Static_assert(offsetof(crash_dump_t, frame_status) == 52U,
               "crash_dump_t frame status offset changed");
_Static_assert(offsetof(crash_dump_t, reserved) == 56U,
               "crash_dump_t reserved offset changed");


/* True if a committed dump is present at CRASH_DUMP_BASE. */
int crash_dump_present(void);

/*
 * Invalidate the dump so a subsequent reset does not report it again.
 * The captured fields remain readable; only the magic is cleared.
 */
void crash_dump_clear(void);

#if STM32C011_CRASH_DUMP_UART_ENABLE
/* Transmit one complete record; returns 1 only after the final byte flushes. */
int crash_dump_uart_report(const volatile crash_dump_t *dump);
#endif


static inline void crash_dump_fill(crash_dump_t *d,
                                   const uint32_t frame[8],
                                   uint32_t exc_return,
                                   uint32_t fault_type,
                                   uint32_t fault_sp)
{
    unsigned int i;

    d->magic = CRASH_DUMP_MAGIC;
    d->timestamp = 0U;
    d->fault_type = fault_type;
    d->exc_return = exc_return;
    d->fault_sp = fault_sp;
    for (i = 0; i < 8; i++) {
        d->frame[i] = frame[i];
    }
    d->frame_status = CRASH_DUMP_FRAME_VALID;
    d->reserved[0] = 0U;
    d->reserved[1] = 0U;
}

/*
 * Magic is written last by the capture path, so it is the sole validity and
 * commit marker. A zero frame status is still a valid record: it means the
 * captured stack pointer was unsafe to dereference.
 */
static inline int crash_dump_valid(const crash_dump_t *d)
{
    return d->magic == CRASH_DUMP_MAGIC;
}

/*
 * The exception entry assembly mirrors this check before loading frame[]:
 * the complete eight-word frame must be aligned and inside usable SRAM.
 */
static inline int crash_dump_frame_address_valid(uint32_t frame_address)
{
    return (frame_address & 0x07U) == 0U &&
           frame_address >= CRASH_DUMP_END &&
           frame_address <= CRASH_DUMP_RAM_END - CRASH_DUMP_FRAME_SIZE;
}

#endif /* CRASH_DUMP_H */
