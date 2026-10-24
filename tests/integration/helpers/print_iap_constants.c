/*
 * Host helper for tests/integration/test_iap.py.
 *
 * Compiles against bootloader/fw_iap.h with the host gcc, then prints
 * protocol constants as NAME=decimal so pytest can compare them to tools/iap.py.
 */

#include <stdio.h>

#include "fw_iap.h"
#include "fw_footer.h"

int main(void)
{
    printf("IAP_ACK=%u\n", (unsigned)IAP_ACK);
    printf("IAP_NAK=%u\n", (unsigned)IAP_NAK);
    printf("FW_VERSION_SIZE=%u\n", (unsigned)FW_VERSION_SIZE);
    printf("FW_MAGIC=%u\n", (unsigned)FW_MAGIC);
    return 0;
}
