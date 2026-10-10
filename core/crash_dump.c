#include "crash_dump.h"

#include "device.h"
#include "system.h"

/* Firmware defaults; host tests override these before including this file. */

#ifndef CRASH_DUMP_DMB
/* Instruction to make the memory system observe all memory accesses issued before
   this call. Does not stall - non-memory instructions can keep running. */
#define CRASH_DUMP_DMB() __asm__ volatile("dmb" ::: "memory")
#endif

#ifndef CRASH_DUMP_DSB
/* Instruction to complete all memory access instructions issued before this call.
   Stalls execution until all pending memory transactions, cache operations, etc.
   are fully finished. */
#define CRASH_DUMP_DSB() __asm__ volatile("dsb" ::: "memory")
#endif

#ifndef CRASH_DUMP_READ_MSP
#define CRASH_DUMP_READ_MSP(dst) __asm__ volatile("mrs %0, msp" : "=r"(dst))
#endif

#ifndef CRASH_DUMP_READ_PSP
#define CRASH_DUMP_READ_PSP(dst) __asm__ volatile("mrs %0, psp" : "=r"(dst))
#endif

void crash_dump_capture_staged(uint32_t exc_return,
                               uint32_t fault_type,
                               uint32_t aux)
{
    volatile crash_dump_t *dump = (volatile crash_dump_t *)CRASH_DUMP_BASE;

    /* Invalidate first; the old payload is not trusted during a recapture. */
    dump->magic = 0U;

/* CFSR..BFAR exist on Mainline cores; the same addresses are reserved on M0+. */
#if defined(__ARM_ARCH_7M__) || defined(__ARM_ARCH_7EM__) || \
    defined(__ARM_ARCH_8M_MAIN__) || defined(__ARM_ARCH_8_1M_MAIN__)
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

    dump->icsr = SCB_ICSR;

    dump->reserved    = 0U;
    dump->timestamp   = 0U; /* TODO: no time source is configured yet */
    dump->fault_type  = fault_type;
    dump->exc_return  = exc_return;
    dump->iap_request = 0U;
    dump->aux         = aux;

    /* Publish the complete payload before exposing the magic. */
    CRASH_DUMP_DMB(); /* Order payload writes before magic. */
    dump->magic = CRASH_DUMP_MAGIC;
    CRASH_DUMP_DSB(); /* Ensure magic reaches SRAM before halt. */

#ifdef CRASH_DUMP_UART_ENABLED
    if (crash_dump_uart_report(dump)) {
        /* Mark the dump invalid in SRAM if already transferred via USART. */
        crash_dump_clear();
    }
#endif

    system_halt();
}

void crash_dump_capture(const uint32_t *frame,
                        uint32_t exc_return,
                        uint32_t fault_type,
                        uint32_t aux,
                        const uint32_t *cpu)
{
    volatile crash_dump_t *dump = (volatile crash_dump_t *)CRASH_DUMP_BASE;
    const uintptr_t fault_sp    = (uintptr_t)frame;
    uint32_t frame_status       = CRASH_DUMP_FRAME_INVALID;

    /* Clear magic before the first payload write. */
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
    dump->fault_sp     = (uint32_t)fault_sp;
    dump->frame_status = frame_status;

    if (cpu != 0) {
        for (unsigned i = 0U; i < 8U; i++) {
            dump->callee[i] = cpu[i];
        }
        dump->msp = cpu[8];
        dump->psp = cpu[9];
    } else {
        for (unsigned i = 0U; i < 8U; i++) {
            dump->callee[i] = 0U;
        }
        uint32_t msp;
        uint32_t psp;

        /* RTOS watchdog expiry still has a real SP. */
        CRASH_DUMP_READ_MSP(msp);
        CRASH_DUMP_READ_PSP(psp);
        dump->msp = msp;
        dump->psp = psp;
    }

    /* Write SCB, magic, optional UART, then halt. */
    crash_dump_capture_staged(exc_return, fault_type, aux);
}

int crash_dump_present(void)
{
    const volatile uint32_t *magic = (const volatile uint32_t *)CRASH_DUMP_BASE;

    return *magic == CRASH_DUMP_MAGIC;
}

void crash_dump_clear(void)
{
    volatile uint32_t *magic = (volatile uint32_t *)CRASH_DUMP_BASE;

    /* Invalidate but leave the captured payload available to a debugger. */
    *magic = 0U;
    CRASH_DUMP_DSB();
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
