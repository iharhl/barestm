#ifndef RTOS_TASK_H
#define RTOS_TASK_H

/**
 * @file
 * @brief Static preemptive tasks. Initialize once from a static const table.
 *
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
#define RTOS_PRIO_LOWEST      (RTOS_PRIO_COUNT - 1U) /**< idle */
#define RTOS_PRIO_USER_LOWEST (RTOS_PRIO_LOWEST - 1U)
#define RTOS_WAIT_FOREVER     UINT32_MAX

/**
 * @brief Smallest stack_bytes rtos_init accepts: frame + r4-r11 + guard word,
 * 8-byte aligned.
 */
#define RTOS_STACK_MIN_SIZE   72U

/* Forward declaration as rtos_mutex.h also includes this header. */
struct rtos_mutex;

/** @brief Task states. rtos_init moves a TCB out of INACTIVE. */
typedef enum {
    RTOS_STATE_INACTIVE = 0,
    RTOS_STATE_READY    = 1,
    RTOS_STATE_RUNNING  = 2,
    RTOS_STATE_DELAYED  = 3, /**< rtos_delay or rtos_delay_until */
    RTOS_STATE_WAITING  = 4, /**< semaphore, event, or queue */
} rtos_task_state_t;

/** @brief Task control block. Fields are kernel-owned. */
typedef struct rtos_tcb {
    uint32_t *sp;     /**< saved PSP; PendSV loads this from offset 0 */
    uint8_t prio;     /**< base; 0 = most urgent, 14 = lowest user */
    uint8_t run_prio; /**< runtime prio (can be higher due to mutex ceiling) */
    uint8_t state;    /**< rtos_task_state_t */
    bool wait_result; /**< true = woken by an object, false = timeout */
    uint32_t *stack_low;   /**< stack's lowest word is the overflow guard */
    struct rtos_tcb *next; /**< ready FIFO queue or a wait queue */
    struct rtos_tcb **wait_head; /**< queue to unlink on timeout */
    struct rtos_mutex *held; /**< mutexes this task owns, most-recent first */
    uint32_t delay_ticks;    /**< ticks left in a delay or wait */
#ifdef RTOS_WDG_ENABLED
    uint32_t wdg_period;    /**< 0 = stopped; reload value for feed */
    uint32_t wdg_remaining; /**< 0 = stopped; elapsed tick countdown */
#endif
    uint32_t event_bits; /**< pending event flags, set by rtos_event_set */
    uint32_t wait_arg;   /**< event mask then matched bits, or a queue item */
} rtos_tcb_t;

_Static_assert(offsetof(rtos_tcb_t, sp) == 0,
               "PendSV loads saved PSP from the first TCB field");
_Static_assert(offsetof(rtos_tcb_t, wait_result) < 32U,
               "TCB bytes must stay in LDRB/STRB immediate reach");

/** @brief One entry of the task table passed to rtos_init. */
typedef struct {
    rtos_tcb_t *tcb;      /**< zeroed TCB with static storage */
    void (*fn)(void *);   /**< task entry */
    void *arg;            /**< arguments passed to fn */
    void *stack;          /**< 8-byte aligned, static storage */
    uint32_t stack_bytes; /**< stack size, multiple of 8, >= RTOS_STACK_MIN_SIZE */
    uint8_t prio;         /**< 0..RTOS_PRIO_USER_LOWEST */
    const char *name;     /**< optional, for rtos_task_info; may be 0 */
} rtos_task_config_t;

/** @brief A task's state. */
typedef struct {
    const rtos_tcb_t *tcb;
    const char *name; /**< from the config table, "idle" for idle, may be 0 */
    /**
     * Wait list of the object a WAITING task blocks on: &sem.wait_head,
     * &q.recv_wait, or &q.send_wait. 0 for an event wait or any other state.
     */
    const void *wait_list;
    uint32_t delay_ticks;  /**< ticks left, RTOS_WAIT_FOREVER, or 0 */
    uint32_t stack_bytes;  /**< task's stack size */
    uint32_t stack_unused; /**< amount of unused bytes in the task's stack */
    rtos_task_state_t state;
    uint8_t prio;     /**< base prio */
    uint8_t run_prio; /**< runtime prio */
} rtos_task_info_t;

/**
 * @brief Set up the tasks from the config.
 *
 * TCBs must initially be zeroed.
 *
 * @param tasks Task table with static storage.
 * @param count Entries in @p tasks, 1..255.
 *
 * @note Call once, from main before enabling task-producing interrupts.
 */
void rtos_init(const rtos_task_config_t *tasks, size_t count);

/**
 * @brief Add the idle task and switch to the first task. Never returns.
 *
 * @note Call from main after rtos_init.
 */
void rtos_start(void) ATTR_NORETURN;

/**
 * @brief Block the running task for @p ticks.
 *
 * @param ticks Ticks to block. 0 yields, RTOS_WAIT_FOREVER halts.
 *
 * @note Task context only, with no mutex held and no crit nested.
 */
void rtos_delay(uint32_t ticks);

/**
 * @brief Block until *last_wake + period, then advance *last_wake by period.
 *
 * @param last_wake Seed with rtos_tick_count(). Reseed to drop the missed
 *                  periods. Null halts.
 * @param period    Ticks between wakes. 0 or RTOS_WAIT_FOREVER halts.
 *
 * @note Same rules as rtos_delay.
 *
 * @retval true  Blocked.
 * @retval false The deadline had already passed.
 */
bool rtos_delay_until(uint32_t *last_wake, uint32_t period);

/**
 * @brief Requeue behind tasks of the same priority and reschedule.
 *
 * @note Same rules as rtos_delay.
 */
void rtos_yield(void);

/** @brief Ticks since rtos_start, wrapping at 2^32. */
uint32_t rtos_tick_count(void);

/**
 * @brief Number of tasks in the static table order, then idle once rtos_start
 * has added it.
 *
 * @return Task count, 0 before rtos_init.
 */
size_t rtos_task_count(void);

/**
 * @brief Copy the task at @p index into *info.
 *
 * @param[in]  index 0 .. rtos_task_count() - 1.
 * @param[out] info  Receives the task's state. Null halts.
 *
 * @retval true  Copied.
 * @retval false @p index is out of range.
 */
bool rtos_task_info(size_t index, rtos_task_info_t *info);

/**
 * @brief The running task.
 *
 * @return The running task, or 0 before rtos_start. From an ISR, the task it
 *         interrupted.
 */
const rtos_tcb_t *rtos_task_self(void);

/**
 * @brief Bytes at the bottom of a task's stack that still hold the init fill,
 * guard word excluded.
 *
 * @param tcb A task rtos_init or rtos_start set up, otherwise it halts.
 *
 * @return Unused stack bytes.
 */
uint32_t rtos_task_stack_unused(const rtos_tcb_t *tcb);

/**
 * @brief Stack-overflow callback.
 *
 * The weak default records a crash of type CRASH_FAULT_RTOS_STACK with the TCB
 * in aux and halts. Define a strong one to replace it.
 *
 * @param tcb Task whose stack overflowed.
 *
 * @note Called from PendSV with IRQs masked, so it must not block or call
 *       kernel APIs, and it must not return.
 */
void rtos_stack_overflow_cb(const rtos_tcb_t *tcb) ATTR_NORETURN;

#endif /* RTOS_TASK_H */
