#include "system.h"

int main(void)
{
    /* Runtime div so the link must pull __aeabi_uidiv from libgcc. */
    volatile unsigned num = 10U;
    volatile unsigned den = 3U;
    volatile unsigned res = num / den;
    (void)res;

    system_halt();
}
