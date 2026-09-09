/*
 * Host helper for tests/integration/test_layout_contract.py.
 *
 * Compiles against device/stm32c011xx/layout.h with the host gcc, then prints each layout
 * constant as NAME=decimal so the pytest can compare them to tools/layout.py.
 * That catches C/Python drift without maintaining a hand-written mirror table.
 */

#include <stdio.h>
#include <stdint.h>

#include "layout.h"
#include "flash.h"
#include "fw_verify.h"

int main(void)
{
    printf("FLASH_BASE=%u\n", (unsigned)FLASH_BASE);
    printf("FLASH_SIZE=%u\n", (unsigned)FLASH_SIZE);
    printf("SRAM_BASE=%u\n", (unsigned)SRAM_BASE);
    printf("SRAM_SIZE=%u\n", (unsigned)SRAM_SIZE);
    printf("BL_BASE=%u\n", (unsigned)BL_BASE);
    printf("BL_SIZE=%u\n", (unsigned)BL_SIZE);
    printf("FW_BASE=%u\n", (unsigned)FW_BASE);
    printf("FW_SIZE=%u\n", (unsigned)FW_SIZE);
    printf("FW_FOOTER_SIZE=%u\n", (unsigned)FW_FOOTER_SIZE);
    printf("FW_FOOTER_BASE=%u\n", (unsigned)FW_FOOTER_BASE);
    printf("CRASH_DUMP_BASE=%u\n", (unsigned)CRASH_DUMP_BASE);
    printf("CRASH_DUMP_SIZE=%u\n", (unsigned)CRASH_DUMP_SIZE);
    printf("CRASH_DUMP_END=%u\n", (unsigned)CRASH_DUMP_END);
    printf("CRASH_DUMP_RAM_END=%u\n", (unsigned)CRASH_DUMP_RAM_END);
    printf("FW_MAGIC=%u\n", (unsigned)FW_MAGIC);
    printf("FW_MAGIC_SIZE=%u\n", (unsigned)FW_MAGIC_SIZE);
    printf("FW_START_PAGE=%u\n", (unsigned)FW_START_PAGE);
    printf("FLASH_PAGE_SIZE=%u\n", (unsigned)FLASH_PAGE_SIZE);
    printf("FLASH_PROGRAM_SIZE=%u\n", (unsigned)FLASH_PROGRAM_SIZE);
    printf("FLASH_ERASED_BYTE=%u\n", (unsigned)FLASH_ERASED_BYTE);
    printf("FW_IMAGE_MAX_SIZE=%u\n", (unsigned)FW_IMAGE_MAX_SIZE);
    printf("FW_MIN_STACK_SIZE=%u\n", (unsigned)FW_MIN_STACK_SIZE);
    return 0;
}
