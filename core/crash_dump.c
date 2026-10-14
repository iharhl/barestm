#include "crash_dump.h"

#include "cpu.h"
#include "device.h"
#include "system.h"

/* Frame must lie in application SRAM, clear of the dump region. */
static inline int crash_dump_frame_address_valid(uintptr_t frame_address)
{
    return frame_address >= CRASH_DUMP_END &&
           frame_address <= CRASH_DUMP_RAM_END - CRASH_DUMP_FRAME_SIZE;
}

void crash_dump_capture_staged(uint32_t exc_return,
                               uint32_t fault_type,
                               uint32_t aux)
{
    volatile crash_dump_t *dump = (volatile crash_dump_t *)CRASH_DUMP_BASE;

    /* Invalidate first; the old payload is not trusted during a recapture. */
    dump->magic = 0U;

/* CFSR..BFAR exist on Mainline cores but reserved on M0+. */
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

    dump->icsr        = SCB_ICSR;
    dump->timestamp   = 0U; /* TODO: no time source is configured yet */
    dump->fault_type  = fault_type;
    dump->exc_return  = exc_return;
    dump->iap_request = 0U;
    dump->aux         = aux;

    /* Publish the complete payload before exposing the magic. */
    cpu_dmb(); /* Order payload writes before magic. */
    dump->magic = CRASH_DUMP_MAGIC;
    cpu_dsb(); /* Ensure magic reaches SRAM before halt. */

#ifdef CRASH_DUMP_UART_ENABLED
    if (crash_dump_uart_report(dump)) {
        /* Mark the dump invalid in SRAM if already transferred via USART. */
        crash_dump_clear();
    }
#endif

#ifdef RESET_ON_CRASH
    system_reset();
#else
    system_halt();
#endif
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
        msp       = cpu_get_msp();
        psp       = cpu_get_psp();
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
    cpu_dsb();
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
    cpu_dsb();
}

void crash_dump_request_iap(void)
{
    volatile crash_dump_t *dump = (volatile crash_dump_t *)CRASH_DUMP_BASE;

    dump->iap_request = IAP_REQUEST_MAGIC;
    cpu_dsb();
    system_reset();
}

void crash_dump_record_reset_cause(void)
{
    volatile crash_dump_t *dump = (volatile crash_dump_t *)CRASH_DUMP_BASE;
    const uint32_t flags        = RESET_FLAGS_REG;
    uint32_t cause              = 0U;

    cause |= (flags & RESET_FLAG_POR) != 0U ? RESET_CAUSE_POR : 0U;
    cause |= (flags & RESET_FLAG_BOR) != 0U ? RESET_CAUSE_BOR : 0U;
    cause |= (flags & RESET_FLAG_PIN) != 0U ? RESET_CAUSE_PIN : 0U;
    cause |= (flags & RESET_FLAG_SW) != 0U ? RESET_CAUSE_SW : 0U;
    cause |= (flags & RESET_FLAG_IWDG) != 0U ? RESET_CAUSE_IWDG : 0U;
    cause |= (flags & RESET_FLAG_WWDG) != 0U ? RESET_CAUSE_WWDG : 0U;
    cause |= (flags & RESET_FLAG_LPWR) != 0U ? RESET_CAUSE_LPWR : 0U;
    cause |= (flags & RESET_FLAG_OBL) != 0U ? RESET_CAUSE_OBL : 0U;

    /* Flags are cleared below, so none set means no reset since the
     * last record. */
    if (cause == 0U) {
        return;
    }

    /* SRAM content is undefined after power loss: drop stale markers. */
    if ((cause & (RESET_CAUSE_POR | RESET_CAUSE_BOR)) != 0U) {
        dump->magic       = 0U;
        dump->iap_request = 0U;
    }
    dump->reset_cause = cause;
    RESET_FLAGS_REG |= RESET_FLAGS_RMVF;
    cpu_dsb();
}

uint32_t crash_dump_reset_cause(void)
{
    const volatile crash_dump_t *dump =
        (const volatile crash_dump_t *)CRASH_DUMP_BASE;

    return dump->reset_cause;
}
