#include "rtos_miss.h"

#include "crash_dump.h"
#include "rtos_task.h"

void __attribute__((weak)) rtos_on_deadline_miss(rtos_tcb_t *tcb)
{
    (void)tcb;
    crash_dump_capture(0, 0U, CRASH_FAULT_DEADLINE);
}
