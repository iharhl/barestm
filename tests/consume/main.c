#include "system.h"
#include "log.h"

int main(void)
{
    /* Runtime div so the link must pull __aeabi_uidiv from libgcc. */
    volatile unsigned num = 10U;
    volatile unsigned den = 3U;
    volatile unsigned res = num / den;
    (void)res;

    LOG_TEXT("consumer: ");
    LOG_TEXT_N("RTT ready", 3U);
    LOG_HEX32(res);
    LOG_TEXT("\n");
    LOG_FLUSH();

    system_halt();
}
