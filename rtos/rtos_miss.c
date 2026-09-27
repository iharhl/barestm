#include "rtos_miss.h"

#include "crash_dump.h"
#include "rtos_task.h"

/* Weak default: crash dump then halt.
 * Keep tcb mutable so overrides can update the missed task. */
// cppcheck-suppress constParameterPointer
void __attribute__((weak)) rtos_on_deadline_miss(rtos_tcb_t *tcb)
{
    /* SysTick has no stacked fault frame. crash_dump_capture() also halts. */
    crash_dump_capture(0, 0U, CRASH_FAULT_DEADLINE, (uint32_t)(uintptr_t)tcb,
                       0);
}
