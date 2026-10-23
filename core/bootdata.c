#include "bootdata.h"

#include "cpu.h"
#include "device.h"
#include "system.h"

void bootdata_init(void)
{
    volatile bootdata_t *state = BOOTDATA;
    const uint32_t flags       = RESET_FLAGS_REG;
    uint32_t cause             = 0U;

    cause |= (flags & RESET_FLAG_POR) != 0U ? RESET_CAUSE_POR : 0U;
    cause |= (flags & RESET_FLAG_BOR) != 0U ? RESET_CAUSE_BOR : 0U;
    cause |= (flags & RESET_FLAG_PIN) != 0U ? RESET_CAUSE_PIN : 0U;
    cause |= (flags & RESET_FLAG_SW) != 0U ? RESET_CAUSE_SW : 0U;
    cause |= (flags & RESET_FLAG_IWDG) != 0U ? RESET_CAUSE_IWDG : 0U;
    cause |= (flags & RESET_FLAG_WWDG) != 0U ? RESET_CAUSE_WWDG : 0U;
    cause |= (flags & RESET_FLAG_LPWR) != 0U ? RESET_CAUSE_LPWR : 0U;
    cause |= (flags & RESET_FLAG_OBL) != 0U ? RESET_CAUSE_OBL : 0U;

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

int bootdata_iap_consume(void)
{
    if (BOOTDATA->iap_request != BOOTDATA_IAP_MAGIC) {
        return 0;
    }
    BOOTDATA->iap_request = 0U;
    cpu_dsb();
    return 1;
}
