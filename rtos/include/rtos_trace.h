#ifndef RTOS_TRACE_H
#define RTOS_TRACE_H

/**
 * @file
 * @brief Kernel trace hooks.
 *
 * Each hook is a function-like macro that compiles to nothing unless
 * RTOS_TRACE_ENABLED is on and the consumer's rtos_trace_config.h defines it.
 * That header may define any subset and must be on the include path of every
 * target that links the kernel.
 *
 * Kernel hooks run with IRQs masked, inside the kernel lock or PendSV, so they
 * must not block or call kernel APIs other than rtos_tick_count() and
 * rtos_task_self().
 */

#ifdef RTOS_TRACE_ENABLED
#include "rtos_trace_config.h"
#endif

/**
 * @name Task hooks
 * @{
 */

/**
 * @brief PendSV switches tcb out. Not fired when it keeps the same task.
 *
 * tcb->state is READY if tcb can still run (preempted, yielded, or woken again
 * before the switch), DELAYED or WAITING if it blocked.
 */
#ifndef RTOS_TRACE_TASK_SWITCHED_OUT
#define RTOS_TRACE_TASK_SWITCHED_OUT(tcb) ((void)0)
#endif
/**
 * @brief PendSV switches tcb in, right after SWITCHED_OUT with nothing in
 * between. The first switch has no SWITCHED_OUT.
 *
 * In both switch hooks rtos_task_self() is still the outgoing task, 0 on the
 * first switch.
 */
#ifndef RTOS_TRACE_TASK_SWITCHED_IN
#define RTOS_TRACE_TASK_SWITCHED_IN(tcb) ((void)0)
#endif

/** @brief A delayed or waiting tcb wakes into its ready FIFO. */
#ifndef RTOS_TRACE_TASK_READY
#define RTOS_TRACE_TASK_READY(tcb) ((void)0)
#endif

/**
 * @brief The running tcb delays or waits.
 *
 * wait_list is the object's wait list, as in rtos_task_info_t, 0 for a delay
 * or an event wait. tcb->state is DELAYED for a delay, WAITING for a wait.
 */
#ifndef RTOS_TRACE_TASK_BLOCK
#define RTOS_TRACE_TASK_BLOCK(tcb, wait_list, timeout_ticks) ((void)0)
#endif

/** @brief The tick ends tcb's semaphore, event, or queue wait by timeout. */
#ifndef RTOS_TRACE_TASK_TIMEOUT
#define RTOS_TRACE_TASK_TIMEOUT(tcb) ((void)0)
#endif

/** @brief SysTick advanced the tick count to tick_count. */
#ifndef RTOS_TRACE_TICK
#define RTOS_TRACE_TICK(tick_count) ((void)0)
#endif

/** @} */

/**
 * @name API hooks
 * Fired by the matching API call. ok is the call's return value.
 * @{
 */

/**
 * @brief wake is the tick rtos_delay_until waits for, or the one that had
 * already passed when ok is false.
 */
#ifndef RTOS_TRACE_DELAY_UNTIL
#define RTOS_TRACE_DELAY_UNTIL(wake, period, ok) ((void)0)
#endif
#ifndef RTOS_TRACE_SEM_GIVE
#define RTOS_TRACE_SEM_GIVE(sem) ((void)0)
#endif
#ifndef RTOS_TRACE_SEM_TAKE
#define RTOS_TRACE_SEM_TAKE(sem, timeout_ticks, ok) ((void)0)
#endif
/** @brief After the boost: mutex->saved_prio is the run_prio before it. */
#ifndef RTOS_TRACE_MUTEX_LOCK
#define RTOS_TRACE_MUTEX_LOCK(mutex) ((void)0)
#endif
/** @brief After the restore: mutex->saved_prio is the run_prio restored. */
#ifndef RTOS_TRACE_MUTEX_UNLOCK
#define RTOS_TRACE_MUTEX_UNLOCK(mutex) ((void)0)
#endif
#ifndef RTOS_TRACE_EVENT_SET
#define RTOS_TRACE_EVENT_SET(tcb, bits) ((void)0)
#endif
#ifndef RTOS_TRACE_EVENT_WAIT
#define RTOS_TRACE_EVENT_WAIT(mask, timeout_ticks, matched) ((void)0)
#endif
#ifndef RTOS_TRACE_QUEUE_SEND
#define RTOS_TRACE_QUEUE_SEND(q, item, timeout_ticks, ok) ((void)0)
#endif
#ifndef RTOS_TRACE_QUEUE_RECV
#define RTOS_TRACE_QUEUE_RECV(q, item, timeout_ticks, ok) ((void)0)
#endif

/** @} */

/**
 * @name ISR hooks
 * For the application to call at the start and end of its own ISRs. The
 * kernel calls them only around its SysTick handler. exc is the exception
 * number as per IPSR: 15 for SysTick, 16 + IRQn for a device IRQ. They run in
 * the ISR with IRQs unmasked.
 * @{
 */

#ifndef RTOS_TRACE_ISR_ENTER
#define RTOS_TRACE_ISR_ENTER(exc) ((void)0)
#endif
#ifndef RTOS_TRACE_ISR_EXIT
#define RTOS_TRACE_ISR_EXIT(exc) ((void)0)
#endif

/** @} */

#endif /* RTOS_TRACE_H */
