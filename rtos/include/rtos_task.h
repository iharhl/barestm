#ifndef RTOS_TASK_H
#define RTOS_TASK_H

/*
 * Static preemptive tasks. Initialize once from a static const table.
 * Table, TCBs, stacks, and objects must have static storage: the first PendSV
 * discards the MSP call chain from main().
 * User prio is 0..RTOS_PRIO_USER_LOWEST (14). 15 is idle.
 * Link barestm::rtos_preempt. Do not link barestm::malloc in the same image.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "compiler.h"

#ifdef MALLOC_ENABLED
#error "barestm::rtos_preempt cannot be linked with barestm::malloc"
#endif

#define RTOS_PRIO_COUNT       16U
#define RTOS_PRIO_HIGHEST     0U
#define RTOS_PRIO_LOWEST      (RTOS_PRIO_COUNT - 1U) /* idle */
#define RTOS_PRIO_USER_LOWEST (RTOS_PRIO_LOWEST - 1U)
#define RTOS_WAIT_FOREVER     UINT32_MAX

/* Smallest stack_bytes rtos_init accepts: frame + r4-r11 + guard word,
 * 8-byte aligned.
 */
#define RTOS_STACK_MIN_SIZE   72U

/* Forward declaration as rtos_mutex.h also includes this header. */
struct rtos_mutex;

typedef struct rtos_tcb {
    uint32_t *sp;     /* saved PSP; PendSV loads this from offset 0 */
    uint8_t prio;     /* base; 0 = most urgent, 14 = lowest user */
    uint8_t run_prio; /* runtime prio (can be higher due to mutex ceiling) */
    uint8_t state;
    bool wait_result;      /* true = woken by an object, false = timeout */
    uint32_t *stack_low;   /* stack's lowest word is the overflow guard */
    struct rtos_tcb *next; /* ready FIFO queue or a wait queue */
    struct rtos_tcb **wait_head; /* queue to unlink on timeout; 0 for events */
    struct rtos_mutex *held;     /* mutexes this task owns, most-recent first */
    uint32_t delay_ticks;
#ifdef RTOS_WDG_ENABLED
    uint32_t wdg_period;    /* 0 = stopped; reload value for feed */
    uint32_t wdg_remaining; /* 0 = stopped; elapsed tick countdown */
#endif
    uint32_t event_bits; /* pending event flags, set by rtos_event_set */
    uint32_t wait_arg;   /* event mask then matched bits, or a queue item */
} rtos_tcb_t;

_Static_assert(offsetof(rtos_tcb_t, sp) == 0,
               "PendSV loads saved PSP from the first TCB field");
_Static_assert(offsetof(rtos_tcb_t, wait_result) < 32U,
               "TCB bytes must stay in LDRB/STRB immediate reach");

typedef struct {
    rtos_tcb_t *tcb;
    void (*fn)(void *);
    void *arg;
    void *stack;
    uint32_t stack_bytes;
    uint8_t prio;
} rtos_task_config_t;

/* Setup the tasks from the config (1..255 entries). Call once, from main
 * before enabling task-producing interrupts. TCBs must initially be zeroed.
 */
void rtos_init(const rtos_task_config_t *tasks, size_t count);

/* Add the idle task and switch to the first task. Call from main after
 * rtos_init. Never returns.
 */
void rtos_start(void) ATTR_NORETURN;

/* Block the running task for ticks. Zero ticks yields, RTOS_WAIT_FOREVER halts.
 * Task context only, with no mutex held and no crit nested.
 */
void rtos_delay(uint32_t ticks);

/* Block until *last_wake + period, then advance *last_wake by period.
 * Seed *last_wake with rtos_tick_count(). Reseed to drop the missed periods.
 * A null last_wake, a zero or RTOS_WAIT_FOREVER period result in halt.
 *
 * Returns true if it blocked, false if the deadline had already passed.
 */
bool rtos_delay_until(uint32_t *last_wake, uint32_t period);

/* Requeue behind tasks of the same priority and reschedule. Same rules as
 * rtos_delay.
 */
void rtos_yield(void);

/* Ticks since rtos_start, wrapping at 2^32.
 */
uint32_t rtos_tick_count(void);

#endif /* RTOS_TASK_H */
