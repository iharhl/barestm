#ifndef CRASH_DUMP_H
#define CRASH_DUMP_H

#include <stdint.h>

/*
 * Crash-capture record: a single 64-byte frame at the bottom of SRAM.
 *
 * The region is reserved in BOTH linker scripts (their RAM regions start
 * at CRASH_DUMP_BASE + CRASH_DUMP_SIZE), so neither the bootloader's nor
 * the firmware's .data/.bss initialisation ever touches it. SRAM survives
 * reset, so a dump written by a fault handler is still intact when the
 * bootloader runs on the next reset. There is no backtrace: the region
 * holds exactly one hardware exception frame.
 *
 *   SRAM layout (STM32C011, 6 KB):
 *   0x20000000 +-----------------------+
 *               | crash_dump_t (52 B)   |  never re-initialised
 *   0x20000040  +-----------------------+
 *               | .data / .bss / stack  |
 *   0x20001800  +-----------------------+
 */

#define CRASH_DUMP_BASE    0x20000000U
#define CRASH_DUMP_SIZE    64U
#define CRASH_DUMP_END     (CRASH_DUMP_BASE + CRASH_DUMP_SIZE)

/* 0x31504D44 = ASCII "DMP1" as a little-endian 32-bit value. */
#define CRASH_DUMP_MAGIC   0x31504D44U
#define CRASH_DUMP_VERSION 1U

/* fault_type values written by the capture entry points. */
#define CRASH_FAULT_HARDFAULT 1U
#define CRASH_FAULT_NMI       2U

/*
 * Total size: 52 bytes (has 12 spare bytes).
 * The frame registers are captured in the order the Cortex-M0+ pushes them.
 */
typedef struct {
    uint32_t magic;      /* CRASH_DUMP_MAGIC                         */
    uint32_t version;    /* CRASH_DUMP_VERSION                       */
    uint32_t fault_type; /* CRASH_FAULT_*                            */
    uint32_t exc_return; /* EXC_RETURN (LR at handler entry)         */
    uint32_t fault_sp;   /* interrupted stack pointer (= frame base) */
    uint32_t frame[8];   /* stacked r0,r1,r2,r3,r12,lr,pc,xpsr       */
} crash_dump_t;


/* True if a valid dump from a previous run is present at CRASH_DUMP_BASE. */
int crash_dump_present(void);

/*
 * Invalidate the dump so a subsequent reset does not report it again.
 * The captured fields remain readable, only the magic is cleared.
 */
void crash_dump_clear(void);


static inline void crash_dump_fill(crash_dump_t *d,
                                   const uint32_t frame[8],
                                   uint32_t exc_return,
                                   uint32_t fault_type,
                                   uint32_t fault_sp)
{
    unsigned int i;

    d->magic = CRASH_DUMP_MAGIC;
    d->version = CRASH_DUMP_VERSION;
    d->fault_type = fault_type;
    d->exc_return = exc_return;
    d->fault_sp = fault_sp;
    for (i = 0; i < 8; i++) {
        d->frame[i] = frame[i];
    }
}

/* A dump is valid only if magic and version match exactly. */
static inline int crash_dump_valid(const crash_dump_t *d)
{
    return d->magic == CRASH_DUMP_MAGIC &&
           d->version == CRASH_DUMP_VERSION;
}

#endif /* CRASH_DUMP_H */
