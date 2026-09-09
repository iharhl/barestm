#include "unity.h"

#include <stdint.h>
#include <string.h>

#include "rtos_task.h"

/*
 * Host tests for the portable preemptive scheduler.
 *
 * Host setup (mirrors malloc_test):
 *   - unit/stubs/{rtos_crit,system}.h shadow the firmware headers
 *   - rtos_port_* and rtos_on_deadline_miss are supplied here
 *   - ARM rtos_port_cm0plus.c / rtos_miss.c are not compiled
 *   - rtos_host_reset() clears scheduler statics between cases
 */

static volatile int halt_count;
static volatile int miss_count;
static rtos_tcb_t *miss_tcb;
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

void rtos_on_deadline_miss(rtos_tcb_t *tcb)
{
    miss_count++;
    miss_tcb = tcb;
}

#include "rtos_crit.h"
#include "system.h"

#include "rtos_sched.c"
#include "rtos_task.c"
#include "rtos_sem.c"
#include "rtos_mutex.c"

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

static void make_task(rtos_tcb_t *tcb,
                      uint32_t *stack,
                      uint8_t prio,
                      uint32_t budget)
{
    rtos_task_create(tcb, dummy_fn, 0, stack, sizeof(uint32_t) * STACK_WORDS,
                     prio, budget);
}

void setUp(void)
{
    halt_count       = 0;
    miss_count       = 0;
    miss_tcb         = 0;
    host_in_isr      = 0U;
    s_switch_pending = 0U;
    memset(&tcb_a, 0, sizeof(tcb_a));
    memset(&tcb_b, 0, sizeof(tcb_b));
    memset(&tcb_c, 0, sizeof(tcb_c));
    rtos_host_reset();
    rtos_host_crit_reset();
}

void tearDown(void) {}

void test_ready_bitmap_highest_runs_first(void)
{
    make_task(&tcb_a, stack_a, 2U, 0U);
    make_task(&tcb_b, stack_b, 0U, 0U);
    make_task(&tcb_c, stack_c, 14U, 0U);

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
    make_task(&tcb_a, stack_a, 1U, 0U);
    make_task(&tcb_b, stack_b, 1U, 0U);
    rtos_host_start();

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
    make_task(&tcb_a, stack_a, 0U, 0U);
    make_task(&tcb_b, stack_b, 1U, 0U);
    rtos_host_start();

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

    make_task(&tcb_a, stack_a, 0U, 0U);
    make_task(&tcb_b, stack_b, 1U, 0U);
    rtos_sem_init(&sem, 1U);
    rtos_host_start();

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

    make_task(&tcb_a, stack_a, 0U, 0U);
    make_task(&tcb_b, stack_b, 1U, 0U);
    rtos_sem_init(&sem, 0U);
    rtos_host_start();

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

    make_task(&tcb_a, stack_a, 5U, 0U);
    make_task(&tcb_b, stack_b, 7U, 0U);
    rtos_mutex_init(&mutex, 1U);
    rtos_host_start();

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

    make_task(&tcb_a, stack_a, 5U, 0U);
    make_task(&tcb_b, stack_b, 7U, 0U);
    rtos_mutex_init(&outer, 1U);
    rtos_mutex_init(&inner, 3U);
    rtos_host_start();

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

void test_mutex_unlock_outer_first_keeps_inner_ceiling(void)
{
    rtos_mutex_t outer;
    rtos_mutex_t inner;

    make_task(&tcb_a, stack_a, 5U, 0U);
    make_task(&tcb_b, stack_b, 7U, 0U);
    rtos_mutex_init(&outer, 1U);
    rtos_mutex_init(&inner, 3U);
    rtos_host_start();

    rtos_mutex_lock(&outer);
    rtos_mutex_lock(&inner);
    rtos_mutex_unlock(&outer);
    TEST_ASSERT_EQUAL_UINT8(3U, tcb_a.run_prio);
    TEST_ASSERT_NULL(outer.owner);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, inner.owner);
    rtos_mutex_unlock(&inner);
    TEST_ASSERT_EQUAL_UINT8(5U, tcb_a.run_prio);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_tick_before_switch_does_not_complete_delay(void)
{
    make_task(&tcb_a, stack_a, 0U, 0U);
    make_task(&tcb_b, stack_b, 1U, 0U);
    rtos_host_start();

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

void test_tick_does_not_charge_blocked_task_budget(void)
{
    make_task(&tcb_a, stack_a, 0U, 2U);
    make_task(&tcb_b, stack_b, 7U, 0U);
    rtos_host_start();

    rtos_delay(4U);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.used_ticks);
    TEST_ASSERT_EQUAL_INT(0, miss_count);
    rtos_host_switch();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.used_ticks);
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_b.used_ticks);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_mutex_rejects_urgent_base_and_non_owner(void)
{
    rtos_mutex_t mutex;

    make_task(&tcb_a, stack_a, 0U, 0U);
    make_task(&tcb_b, stack_b, 5U, 0U);
    rtos_mutex_init(&mutex, 3U);
    rtos_host_start();

    rtos_mutex_lock(&mutex);
    TEST_ASSERT_EQUAL_INT(1, halt_count);

    rtos_host_reset();
    halt_count = 0;
    memset(&tcb_a, 0, sizeof(tcb_a));
    memset(&tcb_b, 0, sizeof(tcb_b));
    make_task(&tcb_a, stack_a, 5U, 0U);
    make_task(&tcb_b, stack_b, 6U, 0U);
    rtos_mutex_init(&mutex, 3U);
    rtos_host_start();
    rtos_mutex_unlock(&mutex);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_budget_cross_calls_miss_hook(void)
{
    make_task(&tcb_a, stack_a, 0U, 2U);
    make_task(&tcb_b, stack_b, 7U, 0U);
    rtos_host_start();

    rtos_sched_tick();
    TEST_ASSERT_EQUAL_INT(0, miss_count);
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.used_ticks);

    rtos_sched_tick();
    TEST_ASSERT_EQUAL_INT(1, miss_count);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, miss_tcb);
    TEST_ASSERT_EQUAL_UINT32(2U, tcb_a.used_ticks);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_block_while_not_running_halts(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 0U, 0U);
    make_task(&tcb_b, stack_b, 1U, 0U);
    rtos_sem_init(&sem, 0U);
    rtos_host_start();

    rtos_delay(1U);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcb_a.state);
    rtos_delay(1U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);

    rtos_host_reset();
    halt_count = 0;
    memset(&tcb_a, 0, sizeof(tcb_a));
    memset(&tcb_b, 0, sizeof(tcb_b));
    make_task(&tcb_a, stack_a, 0U, 0U);
    make_task(&tcb_b, stack_b, 1U, 0U);
    rtos_sem_init(&sem, 0U);
    rtos_host_start();
    (void)rtos_sem_take(&sem, 4U);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    (void)rtos_sem_take(&sem, 4U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_zero_budget_is_not_charged(void)
{
    make_task(&tcb_a, stack_a, 0U, 0U);
    rtos_host_start();
    rtos_sched_tick();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.used_ticks);
    TEST_ASSERT_EQUAL_INT(0, miss_count);
}

void test_user_prio_15_halts(void)
{
    make_task(&tcb_a, stack_a, RTOS_PRIO_LOWEST, 0U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    TEST_ASSERT_EQUAL_UINT16(0U, rtos_ready_bitmap());
}

void test_budget_resets_on_delay(void)
{
    make_task(&tcb_a, stack_a, 0U, 3U);
    make_task(&tcb_b, stack_b, 7U, 0U);
    rtos_host_start();

    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.used_ticks);
    rtos_delay(2U);
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.used_ticks);

    rtos_host_switch();
    rtos_sched_tick();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    rtos_host_switch();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.used_ticks);
    TEST_ASSERT_EQUAL_INT(0, miss_count);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_budget_does_not_reset_on_yield(void)
{
    make_task(&tcb_a, stack_a, 0U, 3U);
    make_task(&tcb_b, stack_b, 7U, 0U);
    rtos_host_start();

    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.used_ticks);
    rtos_yield();
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.used_ticks);
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_current);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(2U, tcb_a.used_ticks);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_INT(1, miss_count);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_budget_resets_on_sem_take(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 0U, 3U);
    make_task(&tcb_b, stack_b, 7U, 0U);
    rtos_sem_init(&sem, 1U);
    rtos_host_start();

    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.used_ticks);
    TEST_ASSERT_EQUAL_INT(1, rtos_sem_take(&sem, 0U));
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.used_ticks);

    rtos_sem_init(&sem, 0U);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.used_ticks);
    TEST_ASSERT_EQUAL_INT(0, rtos_sem_take(&sem, 4U));
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.used_ticks);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    TEST_ASSERT_EQUAL_INT(0, miss_count);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_delay_while_holding_mutex_halts(void)
{
    rtos_mutex_t mutex;

    make_task(&tcb_a, stack_a, 5U, 0U);
    make_task(&tcb_b, stack_b, 7U, 0U);
    rtos_mutex_init(&mutex, 1U);
    rtos_host_start();

    rtos_mutex_lock(&mutex);
    rtos_delay(1U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_sem_wait_while_holding_mutex_halts(void)
{
    rtos_mutex_t mutex;
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 5U, 0U);
    make_task(&tcb_b, stack_b, 7U, 0U);
    rtos_mutex_init(&mutex, 1U);
    rtos_sem_init(&sem, 0U);
    rtos_host_start();

    rtos_mutex_lock(&mutex);
    (void)rtos_sem_take(&sem, 4U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_sem_try_while_holding_mutex_ok(void)
{
    rtos_mutex_t mutex;
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 5U, 0U);
    make_task(&tcb_b, stack_b, 7U, 0U);
    rtos_mutex_init(&mutex, 1U);
    rtos_sem_init(&sem, 0U);
    rtos_host_start();

    rtos_mutex_lock(&mutex);
    TEST_ASSERT_EQUAL_INT(0, rtos_sem_take(&sem, 0U));
    TEST_ASSERT_EQUAL_INT(0, halt_count);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, mutex.owner);
}

void test_nested_mutex_wait_halts(void)
{
    rtos_mutex_t outer;
    rtos_mutex_t inner;

    make_task(&tcb_a, stack_a, 5U, 0U);
    make_task(&tcb_b, stack_b, 7U, 0U);
    rtos_mutex_init(&outer, 1U);
    rtos_mutex_init(&inner, 1U);
    rtos_host_start();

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

    make_task(&tcb_a, stack_a, 0U, 0U);
    make_task(&tcb_b, stack_b, 1U, 0U);
    rtos_sem_init(&sem, 0U);
    rtos_host_start();

    (void)rtos_crit_enter();
    rtos_delay(1U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);

    rtos_host_reset();
    rtos_host_crit_reset();
    halt_count = 0;
    memset(&tcb_a, 0, sizeof(tcb_a));
    memset(&tcb_b, 0, sizeof(tcb_b));
    make_task(&tcb_a, stack_a, 0U, 0U);
    make_task(&tcb_b, stack_b, 1U, 0U);
    rtos_sem_init(&sem, 0U);
    rtos_host_start();

    (void)rtos_crit_enter();
    (void)rtos_sem_take(&sem, 4U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);

    rtos_host_reset();
    rtos_host_crit_reset();
    halt_count = 0;
    memset(&tcb_a, 0, sizeof(tcb_a));
    memset(&tcb_b, 0, sizeof(tcb_b));
    make_task(&tcb_a, stack_a, 0U, 0U);
    make_task(&tcb_b, stack_b, 1U, 0U);
    rtos_sem_init(&sem, 0U);
    rtos_host_start();

    (void)rtos_crit_enter();
    TEST_ASSERT_EQUAL_INT(0, rtos_sem_take(&sem, 0U));
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_duplicate_tcb_create_halts(void)
{
    make_task(&tcb_a, stack_a, 0U, 0U);
    halt_count = 0;
    rtos_task_create(&tcb_a, dummy_fn, 0, stack_a,
                     sizeof(uint32_t) * STACK_WORDS, 1U, 0U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    TEST_ASSERT_EQUAL_UINT8(0U, tcb_a.prio);
    TEST_ASSERT_EQUAL_UINT16((uint16_t)(1U << 0), rtos_ready_bitmap());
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

    make_task(&tcb_a, stack_a, 5U, 0U);
    make_task(&tcb_b, stack_b, 7U, 0U);
    rtos_mutex_init(&mutex, 1U);
    rtos_host_start();

    rtos_mutex_lock(&mutex);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, mutex.owner);

    mutex.owner = &tcb_b;
    rtos_mutex_lock(&mutex);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    TEST_ASSERT_EQUAL_PTR(&tcb_b, mutex.owner);
}

void test_stack_guard_corrupt_halts_on_switch(void)
{
    make_task(&tcb_a, stack_a, 0U, 0U);
    make_task(&tcb_b, stack_b, 1U, 0U);
    rtos_host_start();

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

        rtos_task_create(&tcbs[i], dummy_fn, 0, stacks[i], sizeof(stacks[i]),
                         prio, 0U);
    }
    rtos_host_start();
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
    make_task(&tcb_a, stack_a, 0U, 0U);
    make_task(&tcb_b, stack_b, 1U, 0U);
    rtos_host_start();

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

void test_create_after_start_halts(void)
{
    make_task(&tcb_a, stack_a, 0U, 0U);
    rtos_host_start();
    halt_count = 0;
    rtos_task_create(&tcb_b, dummy_fn, 0, stack_b,
                     sizeof(uint32_t) * STACK_WORDS, 1U, 0U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_give_from_isr_from_thread_halts(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 0U, 0U);
    rtos_sem_init(&sem, 0U);
    rtos_host_start();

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

    make_task(&tcb_a, stack_a, 2U, 0U);
    make_task(&tcb_b, stack_b, 1U, 0U);
    make_task(&tcb_c, stack_c, 3U, 0U);
    rtos_sem_init(&sem, 0U);
    rtos_host_start();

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
    TEST_ASSERT_EQUAL_PTR(&tcb_a, tcb_b.wait_next);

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

    make_task(&tcb_a, stack_a, 1U, 0U);
    make_task(&tcb_b, stack_b, 1U, 0U);
    make_task(&tcb_c, stack_c, 2U, 0U);
    rtos_sem_init(&sem, 0U);
    rtos_host_start();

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
    TEST_ASSERT_EQUAL_PTR(&tcb_b, tcb_a.wait_next);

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

    make_task(&tcb_a, stack_a, 2U, 0U);
    make_task(&tcb_b, stack_b, 1U, 0U);
    make_task(&tcb_c, stack_c, 3U, 0U);
    rtos_sem_init(&sem, 0U);
    rtos_host_start();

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
    TEST_ASSERT_EQUAL_PTR(&tcb_a, tcb_b.wait_next);

    /* Switch back to C. Three more ticks finish A's timeout. */
    rtos_host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_current);
    rtos_sched_tick();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    rtos_sched_tick();

    /* Assert:
     * - A is READY with wait_result == 0 (timeout);
     * - list is only B (wait_head == B, wait_next == NULL).
     */
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT8(0U, tcb_a.wait_result);
    TEST_ASSERT_EQUAL_PTR(&tcb_b, sem.wait_head);
    TEST_ASSERT_NULL(tcb_b.wait_next);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_sem_give_saturates_at_max(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 0U, 0U);
    rtos_sem_init(&sem, UINT32_MAX);
    rtos_host_start();

    rtos_sem_give(&sem);
    TEST_ASSERT_EQUAL_UINT32(UINT32_MAX, sem.count);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_miss_hook_fires_once_per_job(void)
{
    make_task(&tcb_a, stack_a, 0U, 2U);
    make_task(&tcb_b, stack_b, 7U, 0U);
    rtos_host_start();

    rtos_sched_tick();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_INT(1, miss_count);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_INT(1, miss_count);
    TEST_ASSERT_EQUAL_UINT32(3U, tcb_a.used_ticks);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_stack_min_rejects_64_accepts_72(void)
{
    static uint32_t stack64[16] __attribute__((aligned(8)));
    static uint32_t stack72[18] __attribute__((aligned(8)));

    rtos_task_create(&tcb_a, dummy_fn, 0, stack64, sizeof(stack64), 0U, 0U);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
    TEST_ASSERT_EQUAL_UINT16(0U, rtos_ready_bitmap());

    halt_count = 0;
    memset(&tcb_a, 0, sizeof(tcb_a));
    rtos_task_create(&tcb_a, dummy_fn, 0, stack72, sizeof(stack72), 0U, 0U);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
    TEST_ASSERT_EQUAL_UINT16((uint16_t)(1U << 0), rtos_ready_bitmap());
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
    RUN_TEST(test_mutex_unlock_outer_first_keeps_inner_ceiling);
    RUN_TEST(test_tick_before_switch_does_not_complete_delay);
    RUN_TEST(test_tick_does_not_charge_blocked_task_budget);
    RUN_TEST(test_mutex_rejects_urgent_base_and_non_owner);
    RUN_TEST(test_budget_cross_calls_miss_hook);
    RUN_TEST(test_zero_budget_is_not_charged);
    RUN_TEST(test_block_while_not_running_halts);
    RUN_TEST(test_user_prio_15_halts);
    RUN_TEST(test_budget_resets_on_delay);
    RUN_TEST(test_budget_does_not_reset_on_yield);
    RUN_TEST(test_budget_resets_on_sem_take);
    RUN_TEST(test_delay_while_holding_mutex_halts);
    RUN_TEST(test_sem_wait_while_holding_mutex_halts);
    RUN_TEST(test_sem_try_while_holding_mutex_ok);
    RUN_TEST(test_nested_mutex_wait_halts);
    RUN_TEST(test_block_inside_crit_halts);
    RUN_TEST(test_duplicate_tcb_create_halts);
    RUN_TEST(test_mutex_ceiling_idle_halts);
    RUN_TEST(test_mutex_busy_lock_halts);
    RUN_TEST(test_stack_guard_corrupt_halts_on_switch);
    RUN_TEST(test_tick_scan_many_tasks);
    RUN_TEST(test_delay_forever_halts);
    RUN_TEST(test_sem_null_pointer_halts);
    RUN_TEST(test_mutex_null_pointer_halts);
    RUN_TEST(test_create_after_start_halts);
    RUN_TEST(test_give_from_isr_from_thread_halts);
    RUN_TEST(test_sem_urgent_waiter_wakes_first);
    RUN_TEST(test_sem_same_prio_waiters_fifo);
    RUN_TEST(test_sem_timeout_unlinks_non_head);
    RUN_TEST(test_sem_give_saturates_at_max);
    RUN_TEST(test_miss_hook_fires_once_per_job);
    RUN_TEST(test_stack_min_rejects_64_accepts_72);
    return UNITY_END();
}
