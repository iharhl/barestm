#include "crc.h"
#include "rcc.h"
#include "system.h"

/*
 * These answers use little-endian words and zero-pad the final word.
 * They match the known answers in the host and pytest CRC tests.
 */
static const uint8_t word[] = { 1U, 2U, 3U, 4U };
static const uint8_t zero[] = { 0U };
/*
 * "123456789" at a word-aligned and at an unaligned address, so both
 * crc_calculate() load paths must give the same answer.
 */
static const char check[] ATTR_ALIGNED(4) = "123456789 123456789";

/* Inspect in the debugger: 0 means all five checks passed. */
volatile uint32_t crc_status = UINT32_MAX;
volatile uint32_t observed_crc;

int main(void)
{
    uint32_t status = 0U;

    rcc_enable_crc_clock();
    crc_init();
    if (crc_calculate(zero, 0U) != 0xFFFFFFFFU) {
        status |= 1U << 0;
    }
    if (crc_calculate(zero, sizeof(zero)) != 0xC704DD7BU) {
        status |= 1U << 1;
    }
    if (crc_calculate(word, sizeof(word)) != 0x1DABE74FU) {
        status |= 1U << 2;
    }
    observed_crc = crc_calculate((const uint8_t *)check, 9U);
    if (observed_crc != 0xAFF19057U) {
        status |= 1U << 3;
    }
    if (crc_calculate((const uint8_t *)&check[10], 9U) != 0xAFF19057U) {
        status |= 1U << 4;
    }
    rcc_disable_crc_clock();

    crc_status = status;
    system_halt();
}
