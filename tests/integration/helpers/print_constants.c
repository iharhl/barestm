/*
 * Host helper for the integration tests (read through c_constants.py).
 *
 * Compiles against the firmware headers with the host gcc, then prints
 * layout, image-check and IAP constants as NAME=decimal so pytest can
 * compare them to tools/. That catches C/Python drift without maintaining
 * a hand-written mirror table.
 */

#include <stdio.h>
#include <stdint.h>

#include "fw_footer.h"
#include "iap.h"
#include "layout.h"
#include "verify.h"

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
    printf("SRAM_END=%u\n", (unsigned)SRAM_END);
    printf("BOOTDATA_BASE=%u\n", (unsigned)BOOTDATA_BASE);
    printf("BOOTDATA_SIZE=%u\n", (unsigned)BOOTDATA_SIZE);
    printf("BOOTDATA_END=%u\n", (unsigned)BOOTDATA_END);
    printf("FW_MAGIC=%u\n", (unsigned)FW_MAGIC);
    printf("FW_MAGIC_SIZE=%u\n", (unsigned)FW_MAGIC_SIZE);
    printf("FW_START_PAGE=%u\n", (unsigned)FW_START_PAGE);
    printf("FLASH_PAGE_SIZE=%u\n", (unsigned)FLASH_PAGE_SIZE);
    printf("FLASH_PROGRAM_SIZE=%u\n", (unsigned)FLASH_PROGRAM_SIZE);
    printf("FLASH_ERASED_BYTE=%u\n", (unsigned)FLASH_ERASED_BYTE);
    printf("FW_IMAGE_MAX_SIZE=%u\n", (unsigned)FW_IMAGE_MAX_SIZE);
    printf("FW_MIN_STACK_SIZE=%u\n", (unsigned)FW_MIN_STACK_SIZE);
    printf("FW_VERSION_SIZE=%u\n", (unsigned)FW_VERSION_SIZE);
    printf("IAP_ACK=%u\n", (unsigned)IAP_ACK);
    printf("IAP_NAK=%u\n", (unsigned)IAP_NAK);
    return 0;
}
