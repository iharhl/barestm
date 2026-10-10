#ifndef RTOS_TASK_H
#define RTOS_TASK_H

/*
 * Static preemptive tasks. Initialize once from a static const table.
 * Table, TCBs, stacks, and objects must have static storage: the first PendSV
 * discards the MSP call chain from main().
 * User prio is 0..RTOS_PRIO_USER_LOWEST (14). 15 is idle.
 * Link barestm::rtos_preempt. Do not link barestm::malloc in the same image.
 */

#include <stddef.h>
#include <stdint.h>

#include "compiler.h"

#if defined(MALLOC_ENABLED) && (MALLOC_ENABLED)
#error "barestm::rtos_preempt cannot be linked with barestm::malloc"
#endif

#ifndef RTOS_WDG
#define RTOS_WDG 0
#endif

#define RTOS_PRIO_COUNT       16U
#define RTOS_PRIO_HIGHEST     0U
#define RTOS_PRIO_LOWEST      (RTOS_PRIO_COUNT - 1U) /* idle */
#define RTOS_PRIO_USER_LOWEST (RTOS_PRIO_LOWEST - 1U)
#define RTOS_WAIT_FOREVER     UINT32_MAX

#define RTOS_STATE_INACTIVE   0U
#define RTOS_STATE_READY      1U
#define RTOS_STATE_RUNNING    2U
#define RTOS_STATE_DELAYED    3U
#define RTOS_STATE_WAITING    4U

struct rtos_mutex;

typedef struct rtos_tcb {
    uint32_t *sp;          /* saved PSP; PendSV loads this from offset 0 */
    uint32_t *stack_low;   /* lowest word is the 0xA5A5A5A5 overflow guard */
    struct rtos_tcb *next; /* ready FIFO or semaphore queue, never both */
    struct rtos_tcb **wait_head; /* so tick timeout can unlink this TCB */
    struct rtos_mutex *held;     /* mutexes this task owns, most-recent first */
    uint32_t delay_ticks;
#if RTOS_WDG
    uint32_t wdg_period;    /* 0 = stopped; reload value for feed */
    uint32_t wdg_remaining; /* 0 = stopped; elapsed tick countdown */
#endif
    uint8_t prio;     /* base; 0 = most urgent, 14 = lowest user */
    uint8_t run_prio; /* prio, or the most urgent held mutex ceiling */
    uint8_t state;
    uint8_t wait_result; /* 1 = woken by give, 0 = timeout */
} rtos_tcb_t;

_Static_assert(offsetof(rtos_tcb_t, sp) == 0,
               "PendSV loads saved PSP from the first TCB field");

typedef struct {
    rtos_tcb_t *tcb;
    void (*fn)(void *);
    void *arg;
    void *stack;
    uint32_t stack_bytes;
    uint8_t prio;
} rtos_task_config_t;

/* Call once, from main before enabling task-producing interrupts.
 * 1..255 entries; TCBs must initially be zeroed. No create/delete API.
 */
void rtos_init(const rtos_task_config_t *tasks, size_t count);

void rtos_start(void) NORETURN;

void rtos_delay(uint32_t ticks);
void rtos_yield(void);

#endif /* RTOS_TASK_H */
