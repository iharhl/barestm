#include "bootdata.h"

#include "cpu.h"
#include "device.h"
#include "system.h"

void bootdata_init(void)
{
    volatile bootdata_t *state = BOOTDATA;
    const uint32_t flags       = RESET_FLAGS_REG;
    const uint32_t cause       = RESET_CAUSE_FROM_FLAGS(flags);

    /* No cause set means no reset since the last record. */
    if (cause == 0U) {
        return;
    }

    /* Drop stale markers. */
    if ((cause & (RESET_CAUSE_POR | RESET_CAUSE_BOR)) != 0U) {
        state->crash.magic = 0U;
        state->iap_request = 0U;
    }

    /* Store cause and reset the HW flags. */
    state->reset_cause = cause;
    RESET_FLAGS_REG |= RESET_FLAGS_RMVF;
    cpu_dsb();
}

uint32_t bootdata_reset_cause(void)
{
    return BOOTDATA->reset_cause;
}

void bootdata_iap_enter(void)
{
    BOOTDATA->iap_request = BOOTDATA_IAP_MAGIC;
    cpu_dsb();
    system_reset();
}

bool bootdata_iap_consume(void)
{
    if (BOOTDATA->iap_request != BOOTDATA_IAP_MAGIC) {
        return false;
    }
    BOOTDATA->iap_request = 0U;
    cpu_dsb();
    return true;
}
