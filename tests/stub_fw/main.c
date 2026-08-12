#include <stdint.h>

#include "system.h"

/*
 * Test firmware - C runtime self-test target for bootloader validation.
 *
 * The bootloader jumps here after verifying the CRC footer. Shared package
 * startup (common/startup.c via stm32c011::firmware) then copies .data from
 * flash to RAM and zeroes .bss. main() verifies the result and records the
 * outcome in .noinit variables that startup deliberately leaves untouched.
 *
 * Debugger verification procedure:
 *   1. Flash bootloader.bin @ 0x08000000 and stub_fw_packaged.bin @ 0x08001000.
 *   2. Reset and run.
 *   3. Expect PC in 0x08001000-0x08008000 (firmware region) - proves the
 *      bootloader remapped SCB_VTOR and jumped correctly.
 *   4. In the watch window:
 *        selftest_signature == 0x303143C0  (proves main() ran)
 *        selftest_status    == 0           (proves .data copy + .bss zeroing)
 *      A non-zero selftest_status is a bitmask of the failed checks:
 *        bit 0 -> .bss was not zeroed by startup
 *        bit 1 -> .data was not copied from flash by startup
 */

#define SELFTEST_MAGIC     0x303143C0U
#define SELFTEST_BSS_FAIL  (1U << 0)
#define SELFTEST_DATA_FAIL (1U << 1)

/* .bss: must be zeroed by package startup. */
static uint32_t bss_vars[8];

/* .data: must be copied from flash to RAM by startup. */
static uint32_t data_vars[8] = {
    0x11111111U, 0x22222222U, 0x33333333U, 0x44444444U,
    0x55555555U, 0x66666666U, 0x77777777U, 0x88888888U,
};

/* .noinit: intentionally untouched by startup - inspect after halt. */
__attribute__((section(".noinit"))) uint32_t selftest_signature;
__attribute__((section(".noinit"))) uint32_t selftest_status;

/* .noinit: set to 1 in the debugger watch window before run to force an
   undefined-instruction fault, exercising the crash dump at 0x20000000. */
__attribute__((section(".noinit"))) uint32_t selftest_crash;

int main(void)
{
    uint32_t status = 0;
    unsigned int i;

    for (i = 0; i < 8; i++) {
        if (bss_vars[i] != 0) {
            status |= SELFTEST_BSS_FAIL;
        }
        if (data_vars[i] != 0x11111111U * (i + 1)) {
            status |= SELFTEST_DATA_FAIL;
        }
    }

    selftest_signature = SELFTEST_MAGIC;
    selftest_status    = status;

    /* Manual crash-dump trigger: raises HardFault via an undefined
       instruction, letting the crash-dump capture run and halt. */
    if (selftest_crash == 1) {
        __asm__ __volatile__("udf #0");
    }

    system_halt();
}
