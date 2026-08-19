#ifndef RTOS_TASK_H
#define RTOS_TASK_H

/*
 * Static preemptive tasks. Create before rtos_start(); no delete.
 * TCB, stack, and objects must have static storage: the first PendSV
 * discards the MSP call chain from main().
 * User prio is 0..RTOS_PRIO_USER_LOWEST (14). 15 is idle.
 * budget_ticks is a per-job CPU cap sampled at SysTick; 0 means none.
 * Link barestm::rtos_preempt. Do not link barestm::malloc in the same image.
 */

#include <stddef.h>
#include <stdint.h>

#if defined(BAREST_HAS_MALLOC) && (BAREST_HAS_MALLOC)
#error "barestm::rtos_preempt cannot be linked with barestm::malloc"
#endif

#ifndef RTOS_TASK_MAX
#define RTOS_TASK_MAX 16U
#endif

#define RTOS_PRIO_COUNT       16U
#define RTOS_PRIO_HIGHEST     0U
#define RTOS_PRIO_LOWEST      (RTOS_PRIO_COUNT - 1U) /* idle */
#define RTOS_PRIO_USER_LOWEST (RTOS_PRIO_LOWEST - 1U)
#define RTOS_WAIT_FOREVER     UINT32_MAX

#define RTOS_ST_INACTIVE      0U
#define RTOS_ST_READY         1U
#define RTOS_ST_RUNNING       2U
#define RTOS_ST_DELAYED       3U
#define RTOS_ST_WAITING       4U

struct rtos_mutex;

typedef struct rtos_tcb {
    uint32_t *sp; /* saved PSP; first field for the PendSV port */
    uint32_t *stack_low;
    struct rtos_tcb *next;
    struct rtos_tcb *wait_next;
    struct rtos_tcb **wait_head;
    struct rtos_tcb **wait_tail;
    struct rtos_mutex *held;
    uint32_t delay_ticks;
    uint32_t budget_ticks; /* per-job CPU cap in ticks; 0 = none */
    uint32_t used_ticks;
    uint8_t prio;
    uint8_t run_prio;
    uint8_t state;
    uint8_t wait_result;
} rtos_tcb_t;

_Static_assert(offsetof(rtos_tcb_t, sp) == 0,
               "PendSV loads saved PSP from the first TCB field");

void rtos_task_create(rtos_tcb_t *tcb,
                      void (*fn)(void *),
                      void *arg,
                      void *stack,
                      uint32_t stack_bytes,
                      uint8_t prio,
                      uint32_t budget_ticks);

void rtos_start(void) __attribute__((__noreturn__));

void rtos_delay(uint32_t ticks);
void rtos_yield(void);

#endif /* RTOS_TASK_H */
