#include "crash_dump.h"

#include "system.h"

/* Firmware defaults to DMB/DSB; host tests override to no-ops
   before including this file. */
#ifndef CRASH_DUMP_DMB
#define CRASH_DUMP_DMB() __asm__ volatile("dmb" ::: "memory")
#endif
#ifndef CRASH_DUMP_DSB
#define CRASH_DUMP_DSB() __asm__ volatile("dsb" ::: "memory")
#endif

void crash_dump_capture(const uint32_t *frame,
                        uint32_t exc_return,
                        uint32_t fault_type,
                        uint32_t aux)
{
    volatile crash_dump_t *dump = (volatile crash_dump_t *)CRASH_DUMP_BASE;
    const uintptr_t fault_sp    = (uintptr_t)frame;
    uint32_t frame_status       = CRASH_DUMP_FRAME_INVALID;

    /* Invalidate first; the old payload is not trusted during a recapture. */
    dump->magic = 0U;

    /* Never dereference the fault-provided pointer until this check passes. */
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

    dump->timestamp    = 0U; /* TODO: no time source is configured yet */
    dump->fault_type   = fault_type;
    dump->exc_return   = exc_return;
    dump->fault_sp     = (uint32_t)fault_sp;
    dump->frame_status = frame_status;
    dump->iap_request  = 0U;
    dump->aux          = aux;

    /* Publish the complete payload before exposing the magic. */
    CRASH_DUMP_DMB(); /* Order payload writes before magic. */
    dump->magic = CRASH_DUMP_MAGIC;
    CRASH_DUMP_DSB(); /* Ensure magic reaches SRAM before halt. */

#if CRASH_DUMP_UART_ENABLE
    if (crash_dump_uart_report(dump)) {
        /* Mark the dump invalid in SRAM if already transferred via USART. */
        crash_dump_clear();
    }
#endif

    system_halt();
}

int crash_dump_present(void)
{
    const volatile uint32_t *v = (const volatile uint32_t *)CRASH_DUMP_BASE;

    return v[0] == CRASH_DUMP_MAGIC;
}

void crash_dump_clear(void)
{
    volatile uint32_t *v = (volatile uint32_t *)CRASH_DUMP_BASE;

    /* Invalidate first; leave the captured payload available to a debugger. */
    v[0] = 0U;
    CRASH_DUMP_DSB(); /* Ensure invalidation reaches SRAM. */
}

int crash_dump_iap_requested(void)
{
    const volatile crash_dump_t *dump =
        (const volatile crash_dump_t *)CRASH_DUMP_BASE;

    return dump->iap_request == IAP_REQUEST_MAGIC;
}

void crash_dump_clear_iap_request(void)
{
    volatile crash_dump_t *dump = (volatile crash_dump_t *)CRASH_DUMP_BASE;

    dump->iap_request = 0U;
    CRASH_DUMP_DSB();
}

void crash_dump_request_iap(void)
{
    volatile crash_dump_t *dump = (volatile crash_dump_t *)CRASH_DUMP_BASE;

    dump->iap_request = IAP_REQUEST_MAGIC;
    CRASH_DUMP_DSB();
    system_reset();
}
