#include "crash_dump.h"

#include "bootdata.h"
#include "cpu.h"
#include "device.h"
#include "system.h"

/*
 * The stack crash_dump_save() switches to. Not static as exc_entry.S loads
 * its address.
 */
uint64_t crash_dump_stack[CRASH_STACK_SIZE / sizeof(uint64_t)];

/*
 * Frame must lie in application SRAM, clear of the boot-data region and of
 * crash_dump_stack (the capture runs there, so it would overwrite the frame).
 */
static inline bool crash_dump_frame_address_valid(uintptr_t frame_address)
{
    const uintptr_t stack_lo = (uintptr_t)crash_dump_stack;
    const uintptr_t stack_hi = stack_lo + sizeof(crash_dump_stack);

    return frame_address >= BOOTDATA_END &&
           frame_address <= SRAM_END - CRASH_DUMP_FRAME_SIZE &&
           (frame_address + CRASH_DUMP_FRAME_SIZE <= stack_lo ||
            frame_address >= stack_hi);
}

/* Copy the stacked frame, or zero it when the address is unsafe. */
static void crash_dump_store_frame(volatile crash_dump_t *dump,
                                   const uint32_t *frame)
{
    const uintptr_t fault_sp = (uintptr_t)frame;
    uint32_t frame_status    = CRASH_DUMP_FRAME_INVALID;

    if (crash_dump_frame_address_valid(fault_sp)) {
        const volatile uint32_t *safe_frame = frame;

        for (unsigned i = 0U; i < 8U; i++) {
            dump->frame[i] = safe_frame[i];
        }
        frame_status = CRASH_DUMP_FRAME_VALID;
    } else {
        for (unsigned i = 0U; i < 8U; i++) {
            dump->frame[i] = 0U;
        }
    }
    dump->fault_sp     = (uint32_t)fault_sp;
    dump->frame_status = frame_status;
}

/*
 * C half of crash_dump_save(), entered from exc_entry.S on crash_dump_stack
 * with r4-r11, MSP and PSP already in the record. Validates and copies the
 * stacked frame, reads the SCB fault state, commits the record, then reports
 * over UART (optional) and halts. Arguments as for crash_dump_save().
 * Not static as exc_entry.S branches to it.
 */
ATTR_NORETURN void crash_dump_finish(const uint32_t *frame,
                                     uint32_t exc_return,
                                     uint32_t fault_type,
                                     uint32_t aux)
{
    volatile crash_dump_t *dump = &BOOTDATA->crash;

    /*
     * crash_dump_save already cleared the magic and stored r4-r11, MSP and
     * PSP. Clear again so a direct call never commits a stale record.
     */
    dump->magic = 0U;

    crash_dump_store_frame(dump, frame);

#if CRASH_DUMP_HAS_FAULT_STATUS
    dump->cfsr  = SCB_CFSR;
    dump->hfsr  = SCB_HFSR;
    dump->mmfar = SCB_MMFAR;
    dump->bfar  = SCB_BFAR;
#else
    dump->cfsr  = 0U;
    dump->hfsr  = 0U;
    dump->mmfar = 0U;
    dump->bfar  = 0U;
#endif

    dump->icsr       = SCB_ICSR;
    dump->timestamp  = crash_dump_timestamp_cb();
    dump->fault_type = fault_type;
    dump->exc_return = exc_return;
    dump->aux        = aux;

    /* Publish the complete payload before exposing the magic. */
    cpu_dmb(); /* Order payload writes before magic. */
    dump->magic = CRASH_DUMP_MAGIC;
    cpu_dsb(); /* Ensure magic reaches SRAM before halt. */

#ifdef CRASH_DUMP_UART_ENABLED
    if (crash_dump_uart_report(dump, bootdata_reset_cause())) {
        /* Mark the dump invalid in SRAM if already transferred via USART. */
        crash_dump_clear();
    }
#endif

    system_halt();
}

ATTR_WEAK uint32_t crash_dump_timestamp_cb(void)
{
    return 0U; /* No time source. */
}

bool crash_dump_present(void)
{
    return BOOTDATA->crash.magic == CRASH_DUMP_MAGIC;
}

void crash_dump_clear(void)
{
    /* Invalidate but leave the captured payload available to a debugger. */
    BOOTDATA->crash.magic = 0U;
    cpu_dsb();
}
