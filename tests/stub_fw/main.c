#include <stdint.h>

#include "system.h"
#include "device.h"

/*
 * Test firmware - C runtime self-test target for bootloader validation.
 *
 * The bootloader jumps here after verifying the CRC footer. Shared package
 * startup (core/startup.c via barestm::firmware_handoff) then copies .data
 * from flash to RAM and zeroes .bss. main() checks the RAM contents and
 * records the outcome in debugger-visible variables.
 *
 * Debugger verification procedure:
 *   1. Flash bootloader.bin @ 0x08000000 and stub_fw_packaged.bin @ 0x08001000.
 *   2. Reset and run.
 *   3. Expect PC in 0x08001000-0x08008000 (firmware region) - proves the
 *      bootloader jumped correctly.
 *   4. In the watch window:
 *        selftest_signature == 0x303143C0  (main() ran)
 *        selftest_status    == 0           (RAM contents + exception dispatch)
 *      A non-zero selftest_status is a bitmask of the failed checks:
 *        bit 0 -> .bss was not zeroed by startup
 *        bit 1 -> .data was not copied from flash by startup
 *        bit 2 -> VTOR does not point to the firmware vector table
 *        bit 3 -> the firmware SVC handler did not run
 */

#define SELFTEST_MAGIC     0x303143C0U
#define SELFTEST_BSS_FAIL  (1U << 0)
#define SELFTEST_DATA_FAIL (1U << 1)
#define SELFTEST_VTOR_FAIL (1U << 2)
#define SELFTEST_SVC_FAIL  (1U << 3)

/* .bss: must be zeroed by package startup. */
static volatile uint32_t bss_vars[8];

/* .data: must be copied from flash to RAM by startup. */
static volatile uint32_t data_vars[8] = {
    0x11111111U, 0x22222222U, 0x33333333U, 0x44444444U,
    0x55555555U, 0x66666666U, 0x77777777U, 0x88888888U,
};

static volatile uint32_t svc_seen;

/* Override the startup's weak handler. No peripheral setup is needed. */
void isr_svcall(void)
{
    svc_seen = 1U;
}

/* Keep results available to the debugger after main finishes its work. */
volatile uint32_t selftest_signature = 0U;
volatile uint32_t selftest_status    = UINT32_MAX;

/*
 * Set to 1 in the debugger watch window before run to force an
 * undefined-instruction fault, exercising the crash dump at 0x20000000.
 */
ATTR_SECTION(".noinit") volatile uint32_t selftest_crash;

int main(void)
{
    uint32_t status = 0U;

    for (unsigned i = 0U; i < 8U; i++) {
        if (bss_vars[i] != 0U) {
            status |= SELFTEST_BSS_FAIL;
        }
        if (data_vars[i] != 0x11111111U * (i + 1)) {
            status |= SELFTEST_DATA_FAIL;
        }
    }

    /* VTOR should point at the firmware base. */
    if (SCB_VTOR != FW_BASE) {
        status |= SELFTEST_VTOR_FAIL;
    }

    /* Trigger SVC exception and verify its execution. */
    svc_seen = 0U;
    __asm__ __volatile__("svc #0" ::: "memory");
    if (svc_seen != 1U) {
        status |= SELFTEST_SVC_FAIL;
    }

    selftest_status    = status;
    selftest_signature = SELFTEST_MAGIC;

    /*
     * Manual crash-dump trigger: raises HardFault via an undefined
     * instruction, letting the crash-dump capture run and halt.
     */
    if (selftest_crash == 1) {
        __asm__ __volatile__("udf #0");
    }

    system_halt();
}
