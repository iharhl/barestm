#include "unity.h"

#include <stdint.h>
#include <string.h>

#include "rtos_task.h"

/*
 * Host tests for the portable preemptive scheduler.
 *
 * Host setup (mirrors malloc_test):
 *   - unit/stubs/{rtos_crit,system}.h shadow the firmware headers
 *   - rtos_port_* are supplied here
 *   - ARM rtos_port_cm0plus.c are not compiled
 *   - rtos_host_reset() clears scheduler statics between cases
 */

static volatile int halt_count;
static uint32_t host_in_isr;
static uint8_t s_switch_pending;

void system_halt(void)
{
    halt_count++;
}

void system_reset(void)
{
    halt_count++;
}

#include "rtos_crit.h"
#include "system.h"

#include "rtos_sched.c"
#include "rtos_task.c"
#include "rtos_sem.c"
#include "rtos_mutex.c"
#include "rtos_wdg.c"

static uint32_t wdg_expired_count;
static uint32_t wdg_expired_aux;

/* Exercise the production weak failure handler without halting the host. */
void crash_dump_capture(const uint32_t *frame,
                        uint32_t exc_return,
                        uint32_t fault_type,
                        uint32_t aux,
                        const uint32_t *cpu)
{
    TEST_ASSERT_NULL(frame);
    TEST_ASSERT_NULL(cpu);
    TEST_ASSERT_EQUAL_UINT32(0U, exc_return);
    TEST_ASSERT_EQUAL_UINT32(CRASH_FAULT_WDG, fault_type);
    TEST_ASSERT_EQUAL_UINT32(1U, s_host_primask);
    wdg_expired_count++;
    wdg_expired_aux = aux;
}

/*
 * Host port: pend records a flag; rtos_host_switch() takes it.
 * Crit-exit does not auto-switch. This checks pend-vs-take ordering, not
 * PendSV / PSP / register frames.
 */

void rtos_host_clear_pend(void)
{
    s_switch_pending = 0U;
}

static uint8_t host_switch_pending(void)
{
    return s_switch_pending;
}

void rtos_port_stack_init(rtos_tcb_t *tcb,
                          void (*fn)(void *),
                          void *arg,
                          void *stack,
                          uint32_t stack_bytes)
{
    (void)fn;
    (void)arg;
    tcb->sp = (uint32_t *)(void *)((uint8_t *)stack + stack_bytes);
}

void rtos_port_pend_switch(void)
{
    s_switch_pending = 1U;
}

void rtos_port_start(void)
{
    system_halt();
}

void rtos_port_idle(void) {}

uint32_t rtos_port_in_isr(void)
{
    return host_in_isr;
}

#define STACK_WORDS 32U

static rtos_tcb_t tcb_a;
static rtos_tcb_t tcb_b;
static rtos_tcb_t tcb_c;
static uint32_t stack_a[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t stack_b[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t stack_c[STACK_WORDS] __attribute__((aligned(8)));

static void dummy_fn(void *arg)
{
    (void)arg;
}

/* Staged fixtures exercise the same table initialization as firmware. */
static rtos_task_config_t host_tasks[32];
static size_t host_task_count;

static void make_task(rtos_tcb_t *tcb, uint32_t *stack, uint8_t prio)
{
    host_tasks[host_task_count++] =
        (rtos_task_config_t) { .tcb         = tcb,
                               .fn          = dummy_fn,
                               .stack       = stack,
                               .stack_bytes = sizeof(uint32_t) * STACK_WORDS,
                               .prio        = prio };
}

static void start_tasks(void)
{
    rtos_init(host_tasks, host_task_count);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
    rtos_host_start();
}

void setUp(void)
{
    wdg_expired_count = 0U;
    wdg_expired_aux   = 0U;
    halt_count        = 0;
    host_in_isr       = 0U;
    s_switch_pending  = 0U;
    memset(&tcb_a, 0, sizeof(tcb_a));
    memset(&tcb_b, 0, sizeof(tcb_b));
    memset(&tcb_c, 0, sizeof(tcb_c));
    host_task_count = 0U;
    rtos_host_reset();
    rtos_host_crit_reset();
}

void tearDown(void) {}

void test_ready_bitmap_highest_runs_first(void)
{
    make_task(&tcb_a, stack_a, 2U);
    make_task(&tcb_b, stack_b, 0U);
    make_task(&tcb_c, stack_c, 14U);

    rtos_init(host_tasks, host_task_count);
    TEST_ASSERT_EQUAL_UINT16((uint16_t)((1U << 2) | (1U << 0) | (1U << 14)),
                             rtos_ready_bitmap());
    rtos_host_start();

    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_current);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_RUNNING, tcb_b.state);
    TEST_ASSERT_EQUAL_UINT16((uint16_t)((1U << 2) | (1U << 14)),
                             rtos_ready_bitmap());
    TEST_ASSERT_EQUAL_PTR(&tcb_a, rtos_ready_head(2U));
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_same_prio_fifo_yield(void)
{
    make_task(&tcb_a, stack_a, 1U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();

    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);
    rtos_yield();
    TEST_ASSERT_EQUAL_UINT8(1U, host_switch_pending());
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);
    rtos_host_switch();
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_current);
    rtos_yield();
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_delay_list_wakes_after_ticks(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();

    rtos_delay(3U);
    TEST_ASSERT_EQUAL_UINT8(1U, host_switch_pending());
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT32(3U, tcb_a.delay_ticks);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);
    rtos_host_switch();
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_current);

    rtos_sched_tick();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.delay_ticks);

    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, rtos_ready_head(0U));
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_sem_try_give_and_isr_wake(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 1U);
    start_tasks();

    TEST_ASSERT_EQUAL_INT(1, rtos_sem_take(&sem, 0U));
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());
    TEST_ASSERT_EQUAL_INT(0, rtos_sem_take(&sem, 0U));
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());

    TEST_ASSERT_EQUAL_INT(0, rtos_sem_take(&sem, 4U));
    TEST_ASSERT_EQUAL_UINT8(1U, host_switch_pending());
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT32(4U, tcb_a.delay_ticks);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_current);

    host_in_isr = 1U;
    rtos_sem_give_from_isr(&sem);
    host_in_isr = 0U;
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT8(1U, tcb_a.wait_result);
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_sem_timeout_unlinks_waiter(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();

    (void)rtos_sem_take(&sem, 2U);
    rtos_host_switch();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT8(0U, tcb_a.wait_result);
    TEST_ASSERT_NULL(sem.wait_head);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_mutex_ceiling_boost_and_restore(void)
{
    rtos_mutex_t mutex;

    make_task(&tcb_a, stack_a, 5U);
    make_task(&tcb_b, stack_b, 7U);
    rtos_mutex_init(&mutex, 1U);
    start_tasks();

    rtos_mutex_lock(&mutex);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, mutex.owner);
    TEST_ASSERT_EQUAL_UINT8(1U, tcb_a.run_prio);
    TEST_ASSERT_EQUAL_UINT8(5U, tcb_a.prio);

    rtos_mutex_unlock(&mutex);
    TEST_ASSERT_NULL(mutex.owner);
    TEST_ASSERT_EQUAL_UINT8(5U, tcb_a.run_prio);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_mutex_nested_saves_running_prio(void)
{
    rtos_mutex_t outer;
    rtos_mutex_t inner;

    make_task(&tcb_a, stack_a, 5U);
    make_task(&tcb_b, stack_b, 7U);
    rtos_mutex_init(&outer, 1U);
    rtos_mutex_init(&inner, 3U);
    start_tasks();

    rtos_mutex_lock(&outer);
    TEST_ASSERT_EQUAL_UINT8(1U, tcb_a.run_prio);
    rtos_mutex_lock(&inner);
    TEST_ASSERT_EQUAL_UINT8(1U, tcb_a.run_prio);
    rtos_mutex_unlock(&inner);
    TEST_ASSERT_EQUAL_UINT8(1U, tcb_a.run_prio);
    rtos_mutex_unlock(&outer);
    TEST_ASSERT_EQUAL_UINT8(5U, tcb_a.run_prio);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_mutex_unlock_outer_first_halts(void)
{
    rtos_mutex_t outer;
    rtos_mutex_t inner;

    make_task(&tcb_a, stack_a, 5U);
    make_task(&tcb_b, stack_b, 7U);
    rtos_mutex_init(&outer, 1U);
    rtos_mutex_init(&inner, 3U);
    start_tasks();

    rtos_mutex_lock(&outer);
    rtos_mutex_lock(&inner);
    rtos_mutex_unlock(&outer);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    TEST_ASSERT_EQUAL_UINT8(1U, tcb_a.run_prio);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, outer.owner);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, inner.owner);
    rtos_mutex_unlock(&inner);
    TEST_ASSERT_EQUAL_UINT8(1U, tcb_a.run_prio);
    rtos_mutex_unlock(&outer);
    TEST_ASSERT_EQUAL_UINT8(5U, tcb_a.run_prio);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_tick_before_switch_does_not_complete_delay(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();

    rtos_delay(1U);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcb_a.state);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);

    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.delay_ticks);
    TEST_ASSERT_NULL(rtos_ready_head(0U));

    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_current);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_mutex_rejects_urgent_base_and_non_owner(void)
{
    rtos_mutex_t mutex;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 5U);
    rtos_mutex_init(&mutex, 3U);
    start_tasks();

    rtos_mutex_lock(&mutex);
    TEST_ASSERT_EQUAL_INT(1, halt_count);

    host_task_count = 0U;
    rtos_host_reset();
    halt_count = 0;
    memset(&tcb_a, 0, sizeof(tcb_a));
    memset(&tcb_b, 0, sizeof(tcb_b));
    make_task(&tcb_a, stack_a, 5U);
    make_task(&tcb_b, stack_b, 6U);
    rtos_mutex_init(&mutex, 3U);
    start_tasks();
    rtos_mutex_unlock(&mutex);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_block_while_not_running_halts(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();

    rtos_delay(1U);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcb_a.state);
    rtos_delay(1U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);

    host_task_count = 0U;
    rtos_host_reset();
    halt_count = 0;
    memset(&tcb_a, 0, sizeof(tcb_a));
    memset(&tcb_b, 0, sizeof(tcb_b));
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();
    (void)rtos_sem_take(&sem, 4U);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    (void)rtos_sem_take(&sem, 4U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_user_prio_15_halts(void)
{
    make_task(&tcb_a, stack_a, RTOS_PRIO_LOWEST);
    rtos_init(host_tasks, host_task_count);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    TEST_ASSERT_EQUAL_UINT16(0U, rtos_ready_bitmap());
}

void test_delay_while_holding_mutex_halts(void)
{
    rtos_mutex_t mutex;

    make_task(&tcb_a, stack_a, 5U);
    make_task(&tcb_b, stack_b, 7U);
    rtos_mutex_init(&mutex, 1U);
    start_tasks();

    rtos_mutex_lock(&mutex);
    rtos_delay(1U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_sem_wait_while_holding_mutex_halts(void)
{
    rtos_mutex_t mutex;
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 5U);
    make_task(&tcb_b, stack_b, 7U);
    rtos_mutex_init(&mutex, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();

    rtos_mutex_lock(&mutex);
    (void)rtos_sem_take(&sem, 4U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_sem_try_while_holding_mutex_ok(void)
{
    rtos_mutex_t mutex;
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 5U);
    make_task(&tcb_b, stack_b, 7U);
    rtos_mutex_init(&mutex, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();

    rtos_mutex_lock(&mutex);
    TEST_ASSERT_EQUAL_INT(0, rtos_sem_take(&sem, 0U));
    TEST_ASSERT_EQUAL_INT(0, halt_count);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, mutex.owner);
}

void test_nested_mutex_wait_halts(void)
{
    rtos_mutex_t outer;
    rtos_mutex_t inner;

    make_task(&tcb_a, stack_a, 5U);
    make_task(&tcb_b, stack_b, 7U);
    rtos_mutex_init(&outer, 1U);
    rtos_mutex_init(&inner, 1U);
    start_tasks();

    rtos_mutex_lock(&outer);
    inner.owner = &tcb_b;
    rtos_mutex_lock(&inner);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, outer.owner);
    TEST_ASSERT_EQUAL_PTR(&tcb_b, inner.owner);
}

void test_block_inside_crit_halts(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();

    (void)rtos_crit_enter();
    rtos_delay(1U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);

    host_task_count = 0U;
    rtos_host_reset();
    rtos_host_crit_reset();
    halt_count = 0;
    memset(&tcb_a, 0, sizeof(tcb_a));
    memset(&tcb_b, 0, sizeof(tcb_b));
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();

    (void)rtos_crit_enter();
    (void)rtos_sem_take(&sem, 4U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);

    host_task_count = 0U;
    rtos_host_reset();
    rtos_host_crit_reset();
    halt_count = 0;
    memset(&tcb_a, 0, sizeof(tcb_a));
    memset(&tcb_b, 0, sizeof(tcb_b));
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();

    (void)rtos_crit_enter();
    TEST_ASSERT_EQUAL_INT(0, rtos_sem_take(&sem, 0U));
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_duplicate_tcb_table_halts(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_a, stack_a, 1U);
    rtos_init(host_tasks, host_task_count);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_INACTIVE, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT16(0U, rtos_ready_bitmap());
}

void test_mutex_ceiling_idle_halts(void)
{
    rtos_mutex_t mutex;

    rtos_mutex_init(&mutex, RTOS_PRIO_LOWEST);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_mutex_busy_lock_halts(void)
{
    rtos_mutex_t mutex;

    make_task(&tcb_a, stack_a, 5U);
    make_task(&tcb_b, stack_b, 7U);
    rtos_mutex_init(&mutex, 1U);
    start_tasks();

    rtos_mutex_lock(&mutex);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, mutex.owner);

    mutex.owner = &tcb_b;
    rtos_mutex_lock(&mutex);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    TEST_ASSERT_EQUAL_PTR(&tcb_b, mutex.owner);
}

void test_stack_guard_corrupt_halts_on_switch(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();

    tcb_a.stack_low[0] = 0U;
    rtos_host_switch();
    TEST_ASSERT_GREATER_OR_EQUAL_INT(1, halt_count);
}

void test_tick_scan_many_tasks(void)
{
    enum {
        N = 16
    };
    static rtos_tcb_t tcbs[N];
    static uint32_t stacks[N][STACK_WORDS] __attribute__((aligned(8)));
    uint8_t i;

    memset(tcbs, 0, sizeof(tcbs));
    for (i = 0U; i < N; i++) {
        uint8_t prio = (i < RTOS_PRIO_USER_LOWEST) ? i : RTOS_PRIO_USER_LOWEST;

        make_task(&tcbs[i], stacks[i], prio);
    }
    start_tasks();
    rtos_delay(2U);
    rtos_host_switch();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcbs[0].state);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcbs[0].state);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_delay_forever_halts(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();

    rtos_delay(RTOS_WAIT_FOREVER);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_RUNNING, tcb_a.state);
}

void test_sem_null_pointer_halts(void)
{
    rtos_sem_init(0, 0U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);

    halt_count = 0;
    TEST_ASSERT_EQUAL_INT(0, rtos_sem_take(0, 0U));
    TEST_ASSERT_EQUAL_INT(1, halt_count);

    halt_count = 0;
    rtos_sem_give(0);
    TEST_ASSERT_EQUAL_INT(1, halt_count);

    halt_count = 0;
    rtos_sem_give_from_isr(0);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_mutex_null_pointer_halts(void)
{
    rtos_mutex_init(0, 0U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);

    halt_count = 0;
    rtos_mutex_lock(0);
    TEST_ASSERT_EQUAL_INT(1, halt_count);

    halt_count = 0;
    rtos_mutex_unlock(0);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_init_after_start_halts(void)
{
    make_task(&tcb_a, stack_a, 0U);
    start_tasks();
    halt_count = 0;
    rtos_init(host_tasks, host_task_count);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_give_from_isr_from_thread_halts(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 0U);
    rtos_sem_init(&sem, 0U);
    start_tasks();

    rtos_sem_give_from_isr(&sem);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    TEST_ASSERT_EQUAL_UINT32(0U, sem.count);
}

/*
 * Checks that give wakes the most urgent waiter, even when that waiter
 * arrived second.
 */
void test_sem_urgent_waiter_wakes_first(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 2U);
    make_task(&tcb_b, stack_b, 1U);
    make_task(&tcb_c, stack_c, 3U);
    rtos_sem_init(&sem, 0U);
    start_tasks();

    /* B starts, delays 1 tick -> switch to A. */
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_current);
    rtos_delay(1U);
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);

    /* A blocks forever. Alone on the list -> wait_head == A. */
    TEST_ASSERT_EQUAL_INT(0, rtos_sem_take(&sem, RTOS_WAIT_FOREVER));
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, sem.wait_head);

    /* Switch to C. */
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_current);

    /* One tick: B's delay ends -> switch to B. */
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_b.state);
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_current);

    /* B blocks forever. B is more urgent, so insert puts B ahead of A: B -> A. */
    TEST_ASSERT_EQUAL_INT(0, rtos_sem_take(&sem, RTOS_WAIT_FOREVER));
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_b.state);
    TEST_ASSERT_EQUAL_PTR(&tcb_b, sem.wait_head);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, tcb_b.next);

    /* Switch to C. give wakes the head. */
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_current);
    rtos_sem_give(&sem);

    /* Assert:
     * - B is READY with wait_result == 1;
     * - A still WAITING with wait_result == 0;
     * - wait_head == A.
     */
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_b.state);
    TEST_ASSERT_EQUAL_UINT8(1U, tcb_b.wait_result);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT8(0U, tcb_a.wait_result);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, sem.wait_head);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

/*
 * Checks that equal run_prio still wakes in arrival order
 * (FIFO among equals).
 */
void test_sem_same_prio_waiters_fifo(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 1U);
    make_task(&tcb_b, stack_b, 1U);
    make_task(&tcb_c, stack_c, 2U);
    rtos_sem_init(&sem, 0U);
    start_tasks();

    /* A starts (same prio as B; A was created first, so A runs first).
       Then blocks -> wait_head == A. */
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);
    TEST_ASSERT_EQUAL_INT(0, rtos_sem_take(&sem, 8U));
    TEST_ASSERT_EQUAL_PTR(&tcb_a, sem.wait_head);

    /* Switch to B. B blocks. Same prio, so B goes after A: A -> B. */
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_current);
    TEST_ASSERT_EQUAL_INT(0, rtos_sem_take(&sem, 8U));
    TEST_ASSERT_EQUAL_PTR(&tcb_a, sem.wait_head);
    TEST_ASSERT_EQUAL_PTR(&tcb_b, tcb_a.next);

    /* Switch to C. give wakes the head. */
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_current);
    rtos_sem_give(&sem);

    /* Assert: A is READY, B still WAITING, wait_head == B. */
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_b.state);
    TEST_ASSERT_EQUAL_PTR(&tcb_b, sem.wait_head);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

/*
 * Checks that a timeout can remove a waiter that is not at the head of the
 * semaphore wait list, without breaking the remaining list.
 * With priority-ordered waiters, that matters: the waiter that times out may
 * sit in the middle or at the tail, not at wait_head. wait_unlink has to splice
 * that node out and leave the rest intact.
 */
void test_sem_timeout_unlinks_non_head(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 2U);
    make_task(&tcb_b, stack_b, 1U);
    make_task(&tcb_c, stack_c, 3U);
    rtos_sem_init(&sem, 0U);
    start_tasks();

    /* B starts, delays 1 tick -> switch to A. */
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_current);
    rtos_delay(1U);
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);

    /* A blocks on the empty sem with timeout 4.
       A is the only waiter -> wait_head == A. */
    TEST_ASSERT_EQUAL_INT(0, rtos_sem_take(&sem, 4U));
    TEST_ASSERT_EQUAL_PTR(&tcb_a, sem.wait_head);

    /* Switch to C. */
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_current);

    /* One tick: B's delay ends (READY), A’s countdown is 3. */
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_b.state);
    TEST_ASSERT_EQUAL_UINT32(3U, tcb_a.delay_ticks);

    /* Switch to B. */
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_current);

    /* B blocks with RTOS_WAIT_FOREVER. B is more urgent, so the list is B -> A. */
    TEST_ASSERT_EQUAL_INT(0, rtos_sem_take(&sem, RTOS_WAIT_FOREVER));
    TEST_ASSERT_EQUAL_PTR(&tcb_b, sem.wait_head);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, tcb_b.next);

    /* Switch back to C. Three more ticks finish A's timeout. */
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_current);
    rtos_sched_tick();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    rtos_sched_tick();

    /* Assert:
     * - A is READY with wait_result == 0 (timeout);
     * - list is only B (wait_head == B, next == NULL).
     */
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT8(0U, tcb_a.wait_result);
    TEST_ASSERT_EQUAL_PTR(&tcb_b, sem.wait_head);
    TEST_ASSERT_NULL(tcb_b.next);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_sem_give_saturates_at_max(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 0U);
    rtos_sem_init(&sem, UINT32_MAX);
    start_tasks();

    rtos_sem_give(&sem);
    TEST_ASSERT_EQUAL_UINT32(UINT32_MAX, sem.count);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_init_rejects_stack_below_min_size(void)
{
    /* Largest 8-byte-aligned size below the minimum, then the minimum. */
    static uint32_t stack_small[(RTOS_STACK_MIN_SIZE - 8U) / 4U]
        __attribute__((aligned(8)));
    static uint32_t stack_min[RTOS_STACK_MIN_SIZE / 4U]
        __attribute__((aligned(8)));

    rtos_task_config_t task = { .tcb         = &tcb_a,
                                .fn          = dummy_fn,
                                .stack       = stack_small,
                                .stack_bytes = sizeof(stack_small) };
    rtos_init(&task, 1U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    TEST_ASSERT_EQUAL_UINT16(0U, rtos_ready_bitmap());

    halt_count = 0;
    memset(&tcb_a, 0, sizeof(tcb_a));
    task.stack       = stack_min;
    task.stack_bytes = sizeof(stack_min);
    rtos_init(&task, 1U);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
    TEST_ASSERT_EQUAL_UINT16((uint16_t)(1U << 0), rtos_ready_bitmap());
}

void test_init_rejects_invalid_table_without_partial_initialization(void)
{
    make_task(&tcb_a, stack_a, 1U);
    make_task(&tcb_b, stack_b, RTOS_PRIO_LOWEST);
    rtos_init(host_tasks, host_task_count);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_INACTIVE, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_INACTIVE, tcb_b.state);
    TEST_ASSERT_EQUAL_UINT16(0U, rtos_ready_bitmap());
    TEST_ASSERT_EQUAL_UINT8(0U, rtos_initialized());
}

void test_init_rejects_invalid_count_and_isr(void)
{
    make_task(&tcb_a, stack_a, 0U);
    rtos_init(0, 1U);
    rtos_init(host_tasks, 0U);
    rtos_init(host_tasks, 256U);
    TEST_ASSERT_EQUAL_INT(3, halt_count);
    host_in_isr = 1U;
    rtos_init(host_tasks, host_task_count);
    TEST_ASSERT_EQUAL_INT(4, halt_count);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_INACTIVE, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT8(0U, rtos_initialized());
}

void test_init_rejects_invalid_task_storage(void)
{
    rtos_task_config_t task = { .tcb         = &tcb_a,
                                .fn          = dummy_fn,
                                .stack       = stack_a,
                                .stack_bytes = sizeof(stack_a) };
    task.tcb                = 0;
    rtos_init(&task, 1U);
    task.tcb = &tcb_a;
    task.fn  = 0;
    rtos_init(&task, 1U);
    task.fn    = dummy_fn;
    task.stack = 0;
    rtos_init(&task, 1U);
    task.stack = &stack_a[1];
    rtos_init(&task, 1U);
    task.stack       = stack_a;
    task.stack_bytes = sizeof(stack_a) - 4U;
    rtos_init(&task, 1U);
    task.stack_bytes = sizeof(stack_a);
    tcb_a.state      = RTOS_STATE_READY;
    rtos_init(&task, 1U);
    TEST_ASSERT_EQUAL_INT(6, halt_count);
    TEST_ASSERT_EQUAL_UINT16(0U, rtos_ready_bitmap());
    TEST_ASSERT_EQUAL_UINT8(0U, rtos_initialized());
}

void test_init_accepts_const_table_and_rejects_second_init(void)
{
    static const rtos_task_config_t tasks[] = {
        { .tcb         = &tcb_a,
          .fn          = dummy_fn,
          .stack       = stack_a,
          .stack_bytes = sizeof(stack_a),
          .prio        = 2U },
        { .tcb         = &tcb_b,
          .fn          = dummy_fn,
          .stack       = stack_b,
          .stack_bytes = sizeof(stack_b),
          .prio        = 1U },
    };
    rtos_init(tasks, sizeof(tasks) / sizeof(tasks[0]));
    TEST_ASSERT_EQUAL_INT(0, halt_count);
    TEST_ASSERT_EQUAL_PTR(&tcb_b, rtos_ready_head(1U));
    TEST_ASSERT_EQUAL_PTR(stack_a, tcb_a.stack_low);
    rtos_init(tasks, sizeof(tasks) / sizeof(tasks[0]));
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    rtos_host_start();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_current);
    rtos_delay(1U);
    rtos_host_switch();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_b.state);
}

void test_shared_queue_link_survives_repeated_wait_and_wake(void)
{
    rtos_sem_t sem;
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();
    for (unsigned i = 0U; i < 6U; i++) {
        (void)rtos_sem_take(&sem, 1U);
        rtos_host_switch();
        if ((i & 1U) == 0U) {
            rtos_sched_tick();
            TEST_ASSERT_EQUAL_UINT8(0U, tcb_a.wait_result);
        } else {
            rtos_sem_give(&sem);
            TEST_ASSERT_EQUAL_UINT8(1U, tcb_a.wait_result);
        }
        TEST_ASSERT_NULL(sem.wait_head);
        TEST_ASSERT_NULL(tcb_a.wait_head);
        rtos_host_switch();
        TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);
        TEST_ASSERT_NULL(tcb_a.next);
    }
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_isr_wake_before_switch_preserves_shared_queues(void)
{
    rtos_sem_t sem;
    make_task(&tcb_a, stack_a, 1U);
    make_task(&tcb_b, stack_b, 1U);
    make_task(&tcb_c, stack_c, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();

    (void)rtos_sem_take(&sem, RTOS_WAIT_FOREVER);
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_current);
    (void)rtos_sem_take(&sem, RTOS_WAIT_FOREVER);
    TEST_ASSERT_EQUAL_UINT8(1U, host_switch_pending());
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_b.state);

    /* ISR runs before B's pending PendSV, waking A and then current B. */
    host_in_isr = 1U;
    rtos_sem_give_from_isr(&sem);
    TEST_ASSERT_EQUAL_PTR(&tcb_b, sem.wait_head);
    TEST_ASSERT_NULL(tcb_a.wait_head);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_b.state);
    rtos_sem_give_from_isr(&sem);
    host_in_isr = 0U;
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_current);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_b.state);
    TEST_ASSERT_EQUAL_UINT8(1U, tcb_a.wait_result);
    TEST_ASSERT_EQUAL_UINT8(1U, tcb_b.wait_result);
    TEST_ASSERT_EQUAL_UINT8(1U, host_switch_pending());
    TEST_ASSERT_NULL(sem.wait_head);
    TEST_ASSERT_NULL(tcb_b.wait_head);
    TEST_ASSERT_EQUAL_UINT32(0U, sem.count);
    TEST_ASSERT_EQUAL_PTR(&tcb_c, rtos_ready_head(1U));

    /* C was ready first. Rotate twice to expose lost or duplicate entries. */
    rtos_host_switch();
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_current);
    for (unsigned i = 0U; i < 2U; i++) {
        rtos_yield();
        rtos_host_switch();
        TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);
        rtos_yield();
        rtos_host_switch();
        TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_current);
        rtos_yield();
        rtos_host_switch();
        TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_current);
    }
    TEST_ASSERT_NULL(sem.wait_head);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_nested_mutex_restores_priority_and_preempts_on_final_unlock(void)
{
    rtos_mutex_t outer;
    rtos_mutex_t inner;
    make_task(&tcb_a, stack_a, 5U);
    make_task(&tcb_b, stack_b, 2U);
    rtos_mutex_init(&outer, 2U);
    rtos_mutex_init(&inner, 0U);
    start_tasks();
    rtos_delay(1U);
    rtos_host_switch();
    rtos_mutex_lock(&outer);
    rtos_mutex_lock(&inner);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());
    rtos_mutex_unlock(&inner);
    TEST_ASSERT_EQUAL_UINT8(2U, tcb_a.run_prio);
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());
    rtos_mutex_unlock(&outer);
    TEST_ASSERT_EQUAL_UINT8(5U, tcb_a.run_prio);
    TEST_ASSERT_EQUAL_UINT8(1U, host_switch_pending());
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_current);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

static void assert_wdg_expired(const rtos_tcb_t *tcb)
{
    TEST_ASSERT_EQUAL_UINT32(1U, wdg_expired_count);
    TEST_ASSERT_EQUAL_UINT32((uint32_t)(uintptr_t)tcb, wdg_expired_aux);
    TEST_ASSERT_EQUAL_UINT32(0U, tcb->wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(0U, s_host_primask);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_wdg_unarmed_tasks_do_not_expire(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    for (unsigned i = 0U; i < 8U; i++) {
        rtos_sched_tick();
    }
    rtos_wdg_feed();       /* unarmed feed is a no-op */
    rtos_wdg_stop(&tcb_b); /* unarmed stop is a no-op */
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.wdg_period);
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_b.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(0U, wdg_expired_count);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_wdg_running_task_expires_on_specified_tick(void)
{
    make_task(&tcb_a, stack_a, 0U);
    start_tasks();
    rtos_wdg_start(&tcb_a, 3U);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(2U, tcb_a.wdg_remaining);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(0U, wdg_expired_count);
    rtos_sched_tick();
    assert_wdg_expired(&tcb_a);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_RUNNING, tcb_a.state);
}

void test_wdg_feed_reloads_period_and_stays_armed(void)
{
    make_task(&tcb_a, stack_a, 0U);
    start_tasks();
    rtos_wdg_start(&tcb_a, 3U);
    for (unsigned round = 0U; round < 4U; round++) {
        rtos_sched_tick();
        rtos_sched_tick();
        TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.wdg_remaining);
        rtos_wdg_feed();
        TEST_ASSERT_EQUAL_UINT32(3U, tcb_a.wdg_remaining);
        TEST_ASSERT_EQUAL_UINT32(3U, tcb_a.wdg_period);
    }
    rtos_wdg_feed(); /* repeated feed does not extend past the period */
    TEST_ASSERT_EQUAL_UINT32(3U, tcb_a.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(0U, wdg_expired_count);
    rtos_sched_tick();
    rtos_sched_tick();
    rtos_sched_tick();
    assert_wdg_expired(&tcb_a);
}

void test_wdg_starved_ready_task_expires(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    rtos_wdg_start(&tcb_b, 1U);
    rtos_sched_tick();
    assert_wdg_expired(&tcb_b);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_b.state);
}

void test_wdg_counts_before_pending_delay_switch(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    rtos_wdg_start(&tcb_a, 1U);
    rtos_delay(1U);
    rtos_sched_tick();
    assert_wdg_expired(&tcb_a);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.delay_ticks);
}

void test_wdg_delayed_task_expires_before_sleep_finishes(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    rtos_wdg_start(&tcb_a, 1U);
    rtos_delay(4U);
    rtos_host_switch();
    rtos_sched_tick();
    assert_wdg_expired(&tcb_a);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcb_a.state);
}

void test_wdg_forever_waiting_task_expires(void)
{
    rtos_sem_t sem;
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();
    rtos_wdg_start(&tcb_a, 1U);
    (void)rtos_sem_take(&sem, RTOS_WAIT_FOREVER);
    rtos_host_switch();
    rtos_sched_tick();
    assert_wdg_expired(&tcb_a);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, sem.wait_head);
}

void test_wdg_expiry_precedes_same_tick_wait_timeout(void)
{
    rtos_sem_t sem;
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();
    rtos_wdg_start(&tcb_a, 1U);
    (void)rtos_sem_take(&sem, 1U);
    rtos_host_switch();
    rtos_sched_tick();
    assert_wdg_expired(&tcb_a);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, sem.wait_head);
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.delay_ticks);
}

void test_wdg_wait_timeout_and_isr_wake_do_not_feed(void)
{
    rtos_sem_t sem;
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();
    rtos_wdg_start(&tcb_a, 4U);
    (void)rtos_sem_take(&sem, 1U);
    rtos_host_switch();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(3U, tcb_a.wdg_remaining);
    rtos_host_switch();
    (void)rtos_sem_take(&sem, RTOS_WAIT_FOREVER);
    rtos_host_switch();
    host_in_isr = 1U;
    rtos_sem_give_from_isr(&sem);
    host_in_isr = 0U;
    TEST_ASSERT_EQUAL_UINT32(3U, tcb_a.wdg_remaining);
    rtos_host_switch();
    rtos_wdg_feed();
    TEST_ASSERT_EQUAL_UINT32(4U, tcb_a.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(0U, wdg_expired_count);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_wdg_yield_and_preemption_do_not_feed(void)
{
    make_task(&tcb_a, stack_a, 1U);
    make_task(&tcb_b, stack_b, 1U);
    make_task(&tcb_c, stack_c, 0U);
    start_tasks();
    rtos_delay(1U);
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);
    rtos_wdg_start(&tcb_a, 3U);
    rtos_yield();
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_current);
    rtos_sched_tick();
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_current);
    TEST_ASSERT_EQUAL_UINT32(2U, tcb_a.wdg_remaining);
    rtos_sched_tick();
    rtos_sched_tick();
    assert_wdg_expired(&tcb_a);
}

void test_wdg_feed_reloads_only_current_task(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    rtos_wdg_start(&tcb_a, 3U);
    rtos_wdg_start(&tcb_b, 4U);
    rtos_sched_tick();
    rtos_wdg_feed();
    TEST_ASSERT_EQUAL_UINT32(3U, tcb_a.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(3U, tcb_b.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(0U, wdg_expired_count);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_wdg_start_while_armed_replaces_period_and_reloads(void)
{
    make_task(&tcb_a, stack_a, 0U);
    start_tasks();
    rtos_wdg_start(&tcb_a, 3U);
    rtos_sched_tick();
    host_in_isr = 1U;
    rtos_wdg_start(&tcb_a, 9U);
    host_in_isr = 0U;
    TEST_ASSERT_EQUAL_UINT32(9U, tcb_a.wdg_period);
    TEST_ASSERT_EQUAL_UINT32(9U, tcb_a.wdg_remaining);
    rtos_sched_tick();
    rtos_wdg_feed();
    TEST_ASSERT_EQUAL_UINT32(9U, tcb_a.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(0U, wdg_expired_count);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
    TEST_ASSERT_EQUAL_UINT32(0U, s_host_primask);
}

void test_wdg_stop_disarms_and_allows_restart(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    rtos_wdg_start(&tcb_a, 2U);
    rtos_wdg_start(&tcb_b, 2U);
    rtos_sched_tick();
    host_in_isr = 1U;
    rtos_wdg_stop(&tcb_b);
    host_in_isr = 0U;
    rtos_wdg_stop(&tcb_a);
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.wdg_period);
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_b.wdg_remaining);
    rtos_wdg_feed(); /* stopped: feed does not re-arm */
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.wdg_remaining);
    for (unsigned i = 0U; i < 4U; i++) {
        rtos_sched_tick();
    }
    TEST_ASSERT_EQUAL_UINT32(0U, wdg_expired_count);
    rtos_wdg_start(&tcb_a, 1U);
    rtos_sched_tick();
    assert_wdg_expired(&tcb_a);
}

void test_wdg_isr_start_before_wake(void)
{
    rtos_sem_t sem;
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();
    (void)rtos_sem_take(&sem, RTOS_WAIT_FOREVER);
    rtos_host_switch();
    host_in_isr  = 1U;
    uint32_t key = rtos_crit_enter();
    rtos_wdg_start(&tcb_a, 2U);
    TEST_ASSERT_EQUAL_UINT32(1U, s_host_primask);
    rtos_sem_give_from_isr(&sem);
    rtos_crit_exit(key);
    host_in_isr = 0U;
    TEST_ASSERT_EQUAL_UINT32(2U, tcb_a.wdg_remaining);
    rtos_sched_tick(); /* ready, not yet scheduled */
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.wdg_remaining);
    rtos_host_switch();
    rtos_wdg_feed();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(0U, wdg_expired_count);
    TEST_ASSERT_EQUAL_UINT32(0U, s_host_primask);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_wdg_start_rejects_invalid_task_or_zero_period(void)
{
    make_task(&tcb_a, stack_a, 0U);
    rtos_wdg_start(0, 3U);
    rtos_tcb_t invalid = { 0 };
    rtos_wdg_start(&invalid, 3U);
    rtos_wdg_start(&tcb_a, 3U); /* before kernel init */
    TEST_ASSERT_EQUAL_INT(3, halt_count);
    rtos_init(host_tasks, host_task_count);
    rtos_wdg_start(&invalid, 3U); /* inactive TCB after kernel init */
    rtos_wdg_start(&tcb_a, 0U);
    TEST_ASSERT_EQUAL_INT(5, halt_count);
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.wdg_period);
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(0U, s_host_primask);
}

void test_wdg_zero_period_does_not_change_armed_watchdog(void)
{
    make_task(&tcb_a, stack_a, 0U);
    start_tasks();
    rtos_wdg_start(&tcb_a, 2U);
    rtos_sched_tick();
    rtos_wdg_start(&tcb_a, 0U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    TEST_ASSERT_EQUAL_UINT32(2U, tcb_a.wdg_period);
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(0U, s_host_primask);
}

void test_wdg_stop_rejects_invalid_task(void)
{
    make_task(&tcb_a, stack_a, 0U);
    rtos_wdg_stop(&tcb_a); /* before kernel init */
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    halt_count = 0;
    start_tasks();
    rtos_wdg_stop(0);
    rtos_tcb_t invalid = { 0 };
    rtos_wdg_stop(&invalid);
    TEST_ASSERT_EQUAL_INT(2, halt_count);
    TEST_ASSERT_EQUAL_UINT32(0U, s_host_primask);
}

void test_wdg_feed_rejects_isr_and_nonrunning_context(void)
{
    rtos_wdg_feed();
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    halt_count = 0;
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    rtos_wdg_start(&tcb_a, 3U);
    rtos_sched_tick();
    host_in_isr = 1U;
    rtos_wdg_feed();
    host_in_isr = 0U;
    TEST_ASSERT_EQUAL_UINT32(2U, tcb_a.wdg_remaining);
    rtos_delay(1U); /* current task is no longer RUNNING before PendSV */
    rtos_wdg_feed();
    TEST_ASSERT_EQUAL_INT(2, halt_count);
    TEST_ASSERT_EQUAL_UINT32(2U, tcb_a.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(0U, s_host_primask);
}

void test_wdg_init_clears_and_start_before_scheduler(void)
{
    make_task(&tcb_a, stack_a, 0U);
    tcb_a.wdg_period    = 7U;
    tcb_a.wdg_remaining = 7U;
    rtos_init(host_tasks, host_task_count);
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.wdg_period);
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.wdg_remaining);
    rtos_wdg_start(&tcb_a, 1U);
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.wdg_remaining);
    rtos_host_start();
    rtos_sched_tick();
    assert_wdg_expired(&tcb_a);
}

void test_wdg_expires_while_task_holds_ceiling_mutex(void)
{
    rtos_mutex_t mutex;
    make_task(&tcb_a, stack_a, 2U);
    rtos_mutex_init(&mutex, 0U);
    start_tasks();
    rtos_wdg_start(&tcb_a, 1U);
    rtos_mutex_lock(&mutex);
    rtos_sched_tick();
    assert_wdg_expired(&tcb_a);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, mutex.owner);
    TEST_ASSERT_EQUAL_PTR(&mutex, tcb_a.held);
    TEST_ASSERT_EQUAL_UINT8(0U, tcb_a.run_prio);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_ready_bitmap_highest_runs_first);
    RUN_TEST(test_same_prio_fifo_yield);
    RUN_TEST(test_delay_list_wakes_after_ticks);
    RUN_TEST(test_sem_try_give_and_isr_wake);
    RUN_TEST(test_sem_timeout_unlinks_waiter);
    RUN_TEST(test_mutex_ceiling_boost_and_restore);
    RUN_TEST(test_mutex_nested_saves_running_prio);
    RUN_TEST(test_mutex_unlock_outer_first_halts);
    RUN_TEST(test_tick_before_switch_does_not_complete_delay);
    RUN_TEST(test_mutex_rejects_urgent_base_and_non_owner);
    RUN_TEST(test_block_while_not_running_halts);
    RUN_TEST(test_user_prio_15_halts);
    RUN_TEST(test_delay_while_holding_mutex_halts);
    RUN_TEST(test_sem_wait_while_holding_mutex_halts);
    RUN_TEST(test_sem_try_while_holding_mutex_ok);
    RUN_TEST(test_nested_mutex_wait_halts);
    RUN_TEST(test_block_inside_crit_halts);
    RUN_TEST(test_duplicate_tcb_table_halts);
    RUN_TEST(test_mutex_ceiling_idle_halts);
    RUN_TEST(test_mutex_busy_lock_halts);
    RUN_TEST(test_stack_guard_corrupt_halts_on_switch);
    RUN_TEST(test_tick_scan_many_tasks);
    RUN_TEST(test_delay_forever_halts);
    RUN_TEST(test_sem_null_pointer_halts);
    RUN_TEST(test_mutex_null_pointer_halts);
    RUN_TEST(test_init_after_start_halts);
    RUN_TEST(test_give_from_isr_from_thread_halts);
    RUN_TEST(test_sem_urgent_waiter_wakes_first);
    RUN_TEST(test_sem_same_prio_waiters_fifo);
    RUN_TEST(test_sem_timeout_unlinks_non_head);
    RUN_TEST(test_sem_give_saturates_at_max);
    RUN_TEST(test_init_rejects_stack_below_min_size);
    RUN_TEST(test_init_rejects_invalid_table_without_partial_initialization);
    RUN_TEST(test_init_rejects_invalid_count_and_isr);
    RUN_TEST(test_init_rejects_invalid_task_storage);
    RUN_TEST(test_init_accepts_const_table_and_rejects_second_init);
    RUN_TEST(test_shared_queue_link_survives_repeated_wait_and_wake);
    RUN_TEST(test_isr_wake_before_switch_preserves_shared_queues);
    RUN_TEST(test_nested_mutex_restores_priority_and_preempts_on_final_unlock);
    RUN_TEST(test_wdg_unarmed_tasks_do_not_expire);
    RUN_TEST(test_wdg_running_task_expires_on_specified_tick);
    RUN_TEST(test_wdg_feed_reloads_period_and_stays_armed);
    RUN_TEST(test_wdg_starved_ready_task_expires);
    RUN_TEST(test_wdg_counts_before_pending_delay_switch);
    RUN_TEST(test_wdg_delayed_task_expires_before_sleep_finishes);
    RUN_TEST(test_wdg_forever_waiting_task_expires);
    RUN_TEST(test_wdg_expiry_precedes_same_tick_wait_timeout);
    RUN_TEST(test_wdg_wait_timeout_and_isr_wake_do_not_feed);
    RUN_TEST(test_wdg_yield_and_preemption_do_not_feed);
    RUN_TEST(test_wdg_feed_reloads_only_current_task);
    RUN_TEST(test_wdg_start_while_armed_replaces_period_and_reloads);
    RUN_TEST(test_wdg_stop_disarms_and_allows_restart);
    RUN_TEST(test_wdg_isr_start_before_wake);
    RUN_TEST(test_wdg_start_rejects_invalid_task_or_zero_period);
    RUN_TEST(test_wdg_zero_period_does_not_change_armed_watchdog);
    RUN_TEST(test_wdg_stop_rejects_invalid_task);
    RUN_TEST(test_wdg_feed_rejects_isr_and_nonrunning_context);
    RUN_TEST(test_wdg_init_clears_and_start_before_scheduler);
    RUN_TEST(test_wdg_expires_while_task_holds_ceiling_mutex);
    return UNITY_END();
}
