#ifndef RTOS_H
#define RTOS_H

/**
 * @file
 * @brief Public API of barestm::rtos_preempt.
 *
 * Include this, or the module headers below one by one. Everything else in
 * rtos/ is private to the kernel.
 */

#include "rtos_crit.h"
#include "rtos_event.h"
#include "rtos_mutex.h"
#include "rtos_queue.h"
#include "rtos_sem.h"
#include "rtos_task.h"
#include "rtos_trace.h"
#include "rtos_wdg.h"

#endif /* RTOS_H */
