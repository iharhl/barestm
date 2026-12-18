#include "unity.h"

#include <stdint.h>
#include <string.h>

#include "rtos_task.h"

/*
 * Host tests for the portable preemptive scheduler.
 *
 * Host setup (mirrors malloc_test):
 *   - unit/stubs/{rtos_crit,system}.h shadow the target headers
 *   - rtos_port_* are supplied here
 *   - ARM rtos_port_cm0plus.c are not compiled
 *   - host_sched_reset() clears scheduler statics between cases
 *   - system_halt() longjmps out via helpers/halt_trap.h, leaving any
 *     critical section held exactly as the target would
 */

static uint32_t host_in_isr;
static uint8_t s_switch_pending;

#include "helpers/halt_trap.h"
#include "rtos_crit.h"
#include "system.h"

#define RTOS_TRACE_ENABLED

#include "rtos_sched.c"
#include "rtos_task.c"
#include "rtos_sem.c"
#include "rtos_mutex.c"
#include "rtos_event.c"
#include "rtos_queue.c"
#include "rtos_wdg.c"

static uint32_t crash_count;
static uint32_t crash_type;
static uint32_t crash_aux;

#define TRACE_LOG_SIZE 64U

typedef struct {
    enum trace_id id;
    const void *obj;
    uint32_t a;
    uint32_t b;
    uint32_t c;
    uint32_t primask; /* kernel lock state when the hook ran */
} trace_event_t;

static trace_event_t trace_log[TRACE_LOG_SIZE];
static uint32_t trace_len; /* events fired; only the first 64 are kept */

void trace_host_record(
    enum trace_id id, const void *obj, uint32_t a, uint32_t b, uint32_t c)
{
    if (trace_len < TRACE_LOG_SIZE) {
        trace_log[trace_len] =
            (trace_event_t) { id, obj, a, b, c, s_host_primask };
    }
    trace_len++;
}

/* Check event i of the log, and that its hook ran under the kernel lock. */
static void assert_trace(uint32_t i,
                         enum trace_id id,
                         const void *obj,
                         uint32_t a,
                         uint32_t b,
                         uint32_t c)
{
    TEST_ASSERT_LESS_THAN_UINT32(trace_len, i);
    TEST_ASSERT_EQUAL_INT(id, trace_log[i].id);
    TEST_ASSERT_EQUAL_PTR(obj, trace_log[i].obj);
    TEST_ASSERT_EQUAL_UINT32(a, trace_log[i].a);
    TEST_ASSERT_EQUAL_UINT32(b, trace_log[i].b);
    TEST_ASSERT_EQUAL_UINT32(c, trace_log[i].c);
    TEST_ASSERT_NOT_EQUAL_UINT32(0U, trace_log[i].primask);
}

/* Exercise the production weak watchdog and stack-overflow handlers. */
void crash_dump_save(const uint32_t *frame,
                     uint32_t exc_return,
                     uint32_t fault_type,
                     uint32_t aux)
{
    TEST_ASSERT_NULL(frame);
    TEST_ASSERT_EQUAL_UINT32(0U, exc_return);
    crash_count++;
    crash_type = fault_type;
    crash_aux  = aux;
    system_halt();
}

/*
 * Host port: pend records a flag; host_switch() takes it.
 * Crit-exit does not auto-switch. This checks pend-vs-take ordering, not
 * PendSV / PSP / register frames.
 */

static uint8_t host_switch_pending(void)
{
    return s_switch_pending;
}

/* Clear the scheduler state between tests. */
static void host_sched_reset(void)
{
    g_rtos_tcb_current = 0;
    s_ready_bitmap     = 0U;
    s_tasks            = 0;
    s_task_count       = 0U;
    s_tick_count       = 0U;
    for (uint8_t i = 0U; i < RTOS_PRIO_COUNT; i++) {
        s_ready_fifo_tail[i] = 0;
    }
}

/* PendSV: pick the next task with IRQs masked, as isr_pendsv does. */
static void host_pendsv(void)
{
    uint32_t key = rtos_crit_enter();
    (void)rtos_sched_next();
    rtos_crit_exit(key);
}

/* Switch to the first task, as rtos_start does. */
static void host_start(void)
{
    g_rtos_tcb_current = 0;
    host_pendsv();
}

/* Take the pending switch. */
static void host_switch(void)
{
    s_switch_pending = 0U;
    host_pendsv();
}

/* Head of the ready FIFO for prio, or 0 if empty. */
static rtos_tcb_t *host_ready_head(uint8_t prio)
{
    rtos_tcb_t *tail = s_ready_fifo_tail[prio];

    return tail == 0 ? 0 : tail->next;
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

/* Task entry that never runs on the host. */
static void dummy_fn(void *arg)
{
    (void)arg;
}

/* Staged fixtures exercise the same table initialization as the target. */
static rtos_task_config_t host_tasks[32];
static size_t host_task_count;

/* Add a task to the staged config table. */
static void make_task(rtos_tcb_t *tcb, uint32_t *stack, uint8_t prio)
{
    host_tasks[host_task_count++] =
        (rtos_task_config_t) { .tcb         = tcb,
                               .fn          = dummy_fn,
                               .stack       = stack,
                               .stack_bytes = sizeof(uint32_t) * STACK_WORDS,
                               .prio        = prio };
}

/* Initialize the staged tasks and switch to the first. */
static void start_tasks(void)
{
    rtos_init(host_tasks, host_task_count);
    host_start();
}

/* A halt leaves crit held and tasks mid-flight; tests reuse this to recover. */
static void reset_fixture(void)
{
    crash_count      = 0U;
    crash_type       = 0U;
    crash_aux        = 0U;
    trace_len        = 0U;
    host_in_isr      = 0U;
    s_switch_pending = 0U;
    memset(&tcb_a, 0, sizeof(tcb_a));
    memset(&tcb_b, 0, sizeof(tcb_b));
    memset(&tcb_c, 0, sizeof(tcb_c));
    memset(&s_idle_tcb, 0, sizeof(s_idle_tcb));
    host_task_count = 0U;
    host_sched_reset();
    rtos_host_crit_reset();
}

void setUp(void)
{
    reset_fixture();
}

void tearDown(void) {}

void test_ready_bitmap_highest_runs_first(void)
{
    make_task(&tcb_a, stack_a, 2U);
    make_task(&tcb_b, stack_b, 0U);
    make_task(&tcb_c, stack_c, 14U);

    rtos_init(host_tasks, host_task_count);
    TEST_ASSERT_EQUAL_UINT16((uint16_t)((1U << 2) | (1U << 0) | (1U << 14)),
                             s_ready_bitmap);
    host_start();

    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_RUNNING, tcb_b.state);
    TEST_ASSERT_EQUAL_UINT16((uint16_t)((1U << 2) | (1U << 14)),
                             s_ready_bitmap);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, host_ready_head(2U));
}

void test_same_prio_fifo_yield(void)
{
    make_task(&tcb_a, stack_a, 1U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();

    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
    rtos_yield();
    TEST_ASSERT_EQUAL_UINT8(1U, host_switch_pending());
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
    host_switch();
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);
    rtos_yield();
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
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
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
    host_switch();
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);

    rtos_sched_tick();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.delay_ticks);

    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, host_ready_head(0U));
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
}

void test_tick_count_counts_every_tick_and_wraps(void)
{
    make_task(&tcb_a, stack_a, 0U);
    start_tasks();

    TEST_ASSERT_EQUAL_UINT32(0U, rtos_tick_count());
    rtos_sched_tick();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(2U, rtos_tick_count());

    s_tick_count = UINT32_MAX;
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(0U, rtos_tick_count());
}

void test_sem_try_give_and_isr_wake(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 1U);
    start_tasks();

    TEST_ASSERT_TRUE(rtos_sem_take(&sem, 0U));
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());
    TEST_ASSERT_FALSE(rtos_sem_take(&sem, 0U));
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());

    TEST_ASSERT_FALSE(rtos_sem_take(&sem, 4U));
    TEST_ASSERT_EQUAL_UINT8(1U, host_switch_pending());
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT32(4U, tcb_a.delay_ticks);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);

    host_in_isr = 1U;
    rtos_sem_give(&sem);
    host_in_isr = 0U;
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_TRUE(tcb_a.wait_result);
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
}

void test_sem_timeout_unlinks_waiter(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();

    (void)rtos_sem_take(&sem, 2U);
    host_switch();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_FALSE(tcb_a.wait_result);
    TEST_ASSERT_NULL(sem.wait_head);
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
    EXPECT_HALT(rtos_mutex_unlock(&outer));
    TEST_ASSERT_EQUAL_UINT8(1U, tcb_a.run_prio);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, outer.owner);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, inner.owner);
    rtos_mutex_unlock(&inner);
    TEST_ASSERT_EQUAL_UINT8(1U, tcb_a.run_prio);
    rtos_mutex_unlock(&outer);
    TEST_ASSERT_EQUAL_UINT8(5U, tcb_a.run_prio);
}

void test_tick_before_switch_does_not_complete_delay(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();

    rtos_delay(1U);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcb_a.state);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);

    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.delay_ticks);
    TEST_ASSERT_NULL(host_ready_head(0U));

    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
}

void test_mutex_rejects_urgent_base_and_non_owner(void)
{
    rtos_mutex_t mutex;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 5U);
    rtos_mutex_init(&mutex, 3U);
    start_tasks();

    EXPECT_HALT(rtos_mutex_lock(&mutex));

    reset_fixture();
    make_task(&tcb_a, stack_a, 5U);
    make_task(&tcb_b, stack_b, 6U);
    rtos_mutex_init(&mutex, 3U);
    start_tasks();
    EXPECT_HALT(rtos_mutex_unlock(&mutex));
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
    EXPECT_HALT(rtos_delay(1U));

    reset_fixture();
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();
    (void)rtos_sem_take(&sem, 4U);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    EXPECT_HALT((void)rtos_sem_take(&sem, 4U));
}

void test_user_prio_15_halts(void)
{
    make_task(&tcb_a, stack_a, RTOS_PRIO_LOWEST);
    EXPECT_HALT(rtos_init(host_tasks, host_task_count));
    TEST_ASSERT_EQUAL_UINT16(0U, s_ready_bitmap);
}

void test_delay_while_holding_mutex_halts(void)
{
    rtos_mutex_t mutex;

    make_task(&tcb_a, stack_a, 5U);
    make_task(&tcb_b, stack_b, 7U);
    rtos_mutex_init(&mutex, 1U);
    start_tasks();

    rtos_mutex_lock(&mutex);
    EXPECT_HALT(rtos_delay(1U));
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
    EXPECT_HALT((void)rtos_sem_take(&sem, 4U));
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
    TEST_ASSERT_FALSE(rtos_sem_take(&sem, 0U));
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
    EXPECT_HALT(rtos_mutex_lock(&inner));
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
    EXPECT_HALT(rtos_delay(1U));

    reset_fixture();
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();

    (void)rtos_crit_enter();
    EXPECT_HALT((void)rtos_sem_take(&sem, 4U));

    reset_fixture();
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();

    (void)rtos_crit_enter();
    TEST_ASSERT_FALSE(rtos_sem_take(&sem, 0U));
}

void test_duplicate_tcb_table_halts(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_a, stack_a, 1U);
    EXPECT_HALT(rtos_init(host_tasks, host_task_count));
    TEST_ASSERT_FALSE(rtos_initialized());
}

void test_mutex_ceiling_idle_halts(void)
{
    rtos_mutex_t mutex;

    EXPECT_HALT(rtos_mutex_init(&mutex, RTOS_PRIO_LOWEST));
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
    EXPECT_HALT(rtos_mutex_lock(&mutex));
    TEST_ASSERT_EQUAL_PTR(&tcb_b, mutex.owner);
}

void test_stack_guard_corrupt_halts_on_switch(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();

    tcb_a.stack_low[0] = 0U;
    EXPECT_HALT(host_switch());
    TEST_ASSERT_EQUAL_UINT32(1U, crash_count);
    TEST_ASSERT_EQUAL_UINT32(CRASH_FAULT_RTOS_STACK, crash_type);
    TEST_ASSERT_EQUAL_UINT32((uint32_t)(uintptr_t)&tcb_a, crash_aux);
}

void test_stack_sp_below_stack_reports_overflow(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    rtos_yield();

    /* PendSV saves an SP below the stack, the guard still intact. */
    tcb_a.sp = tcb_a.stack_low - 1;
    EXPECT_HALT((void)rtos_sched_next());
    TEST_ASSERT_EQUAL_UINT32(1U, crash_count);
    TEST_ASSERT_EQUAL_UINT32(CRASH_FAULT_RTOS_STACK, crash_type);
    TEST_ASSERT_EQUAL_UINT32((uint32_t)(uintptr_t)&tcb_a, crash_aux);
    TEST_ASSERT_EQUAL_UINT32(0U, rtos_task_stack_unused(&tcb_a));
}

void test_stack_guard_corrupt_on_incoming_task_reports_it(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    rtos_delay(1U);

    tcb_b.stack_low[0] = 0U;
    EXPECT_HALT(host_switch());
    TEST_ASSERT_EQUAL_UINT32(1U, crash_count);
    TEST_ASSERT_EQUAL_UINT32(CRASH_FAULT_RTOS_STACK, crash_type);
    TEST_ASSERT_EQUAL_UINT32((uint32_t)(uintptr_t)&tcb_b, crash_aux);
}

void test_task_info_lists_table_then_idle(void)
{
    rtos_task_info_t info;

    TEST_ASSERT_EQUAL_size_t(0U, rtos_task_count());
    TEST_ASSERT_FALSE(rtos_task_info(0U, &info));

    make_task(&tcb_a, stack_a, 3U);
    host_tasks[0].name = "a";
    make_task(&tcb_b, stack_b, 7U);
    rtos_init(host_tasks, host_task_count);
    TEST_ASSERT_EQUAL_size_t(2U, rtos_task_count());
    TEST_ASSERT_FALSE(rtos_task_info(2U, &info));

    /* The host port halts at the end of rtos_start, once idle is set up. */
    EXPECT_HALT(rtos_start());
    TEST_ASSERT_EQUAL_size_t(3U, rtos_task_count());

    TEST_ASSERT_TRUE(rtos_task_info(0U, &info));
    TEST_ASSERT_EQUAL_PTR(&tcb_a, info.tcb);
    TEST_ASSERT_EQUAL_STRING("a", info.name);
    TEST_ASSERT_EQUAL_UINT8(3U, info.prio);
    TEST_ASSERT_EQUAL_UINT8(3U, info.run_prio);
    TEST_ASSERT_EQUAL_INT(RTOS_STATE_READY, info.state);
    TEST_ASSERT_EQUAL_UINT32(sizeof(stack_a), info.stack_bytes);
    TEST_ASSERT_EQUAL_UINT32(sizeof(stack_a) - 4U, info.stack_unused);

    TEST_ASSERT_TRUE(rtos_task_info(1U, &info));
    TEST_ASSERT_EQUAL_PTR(&tcb_b, info.tcb);
    TEST_ASSERT_NULL(info.name);

    TEST_ASSERT_TRUE(rtos_task_info(2U, &info));
    TEST_ASSERT_EQUAL_PTR(&s_idle_tcb, info.tcb);
    TEST_ASSERT_EQUAL_STRING("idle", info.name);
    TEST_ASSERT_EQUAL_UINT8(RTOS_PRIO_LOWEST, info.prio);
    TEST_ASSERT_EQUAL_UINT32(sizeof(s_idle_stack), info.stack_bytes);
    TEST_ASSERT_FALSE(rtos_task_info(3U, &info));

    EXPECT_HALT((void)rtos_task_info(0U, 0));
    TEST_ASSERT_TRUE(panic_called);
}

void test_task_info_reports_waits(void)
{
    rtos_task_info_t info;
    rtos_sem_t sem;
    rtos_queue_t q;
    uint32_t buf[1];

    rtos_sem_init(&sem, 0U);
    rtos_queue_init(&q, buf, 1U);
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    make_task(&tcb_c, stack_c, 2U);
    start_tasks();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, rtos_task_self());

    TEST_ASSERT_TRUE(rtos_task_info(0U, &info));
    TEST_ASSERT_EQUAL_INT(RTOS_STATE_RUNNING, info.state);
    TEST_ASSERT_EQUAL_UINT32(0U, info.delay_ticks);
    TEST_ASSERT_NULL(info.wait_list);

    (void)rtos_sem_take(&sem, 5U);
    host_switch();
    TEST_ASSERT_TRUE(rtos_queue_send(&q, 1U, 0U));
    (void)rtos_queue_send(&q, 2U, RTOS_WAIT_FOREVER);
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_c, rtos_task_self());
    (void)rtos_event_wait(1U, 3U);

    TEST_ASSERT_TRUE(rtos_task_info(0U, &info));
    TEST_ASSERT_EQUAL_INT(RTOS_STATE_WAITING, info.state);
    TEST_ASSERT_EQUAL_UINT32(5U, info.delay_ticks);
    TEST_ASSERT_EQUAL_PTR(&sem.wait_head, info.wait_list);

    TEST_ASSERT_TRUE(rtos_task_info(1U, &info));
    TEST_ASSERT_EQUAL_INT(RTOS_STATE_WAITING, info.state);
    TEST_ASSERT_EQUAL_UINT32(RTOS_WAIT_FOREVER, info.delay_ticks);
    TEST_ASSERT_EQUAL_PTR(&q.send_wait, info.wait_list);

    TEST_ASSERT_TRUE(rtos_task_info(2U, &info));
    TEST_ASSERT_EQUAL_INT(RTOS_STATE_WAITING, info.state);
    TEST_ASSERT_EQUAL_UINT32(3U, info.delay_ticks);
    TEST_ASSERT_NULL(info.wait_list);

    /* A give wakes a: its timeout and wait list clear. */
    rtos_sem_give(&sem);
    TEST_ASSERT_TRUE(rtos_task_info(0U, &info));
    TEST_ASSERT_EQUAL_INT(RTOS_STATE_READY, info.state);
    TEST_ASSERT_EQUAL_UINT32(0U, info.delay_ticks);
    TEST_ASSERT_NULL(info.wait_list);
}

void test_trace_switch_block_timeout_and_wake(void)
{
    rtos_sem_t sem;

    rtos_sem_init(&sem, 0U);
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    /* The first switch has no outgoing task. */
    TEST_ASSERT_EQUAL_UINT32(1U, trace_len);
    assert_trace(0U, TR_SWITCHED_IN, &tcb_a, 0U, 0U, 0U);

    /*
     * The host port does not switch inside the call, so the take returns
     * at once and its after-wake hook runs under RTOS_TRACE_LOCKED.
     */
    trace_len = 0U;
    TEST_ASSERT_FALSE(rtos_sem_take(&sem, 2U));
    assert_trace(0U, TR_BLOCK, &tcb_a, (uint32_t)(uintptr_t)&sem.wait_head, 2U,
                 RTOS_STATE_WAITING);
    assert_trace(1U, TR_SEM_TAKE, &sem, 2U, 0U, 0U);
    TEST_ASSERT_EQUAL_UINT32(0U, s_host_primask);

    /* The switch hooks still see the outgoing task as current. */
    host_switch();
    assert_trace(2U, TR_SWITCHED_OUT, &tcb_a, RTOS_STATE_WAITING, 0U, 0U);
    assert_trace(3U, TR_SWITCHED_IN, &tcb_b, (uint32_t)(uintptr_t)&tcb_a, 0U,
                 0U);

    rtos_sched_tick();
    rtos_sched_tick();
    assert_trace(4U, TR_TICK, 0, 1U, 0U, 0U);
    assert_trace(5U, TR_TICK, 0, 2U, 0U, 0U);
    assert_trace(6U, TR_TIMEOUT, &tcb_a, 0U, 0U, 0U);
    assert_trace(7U, TR_READY, &tcb_a, 0U, 0U, 0U);
    TEST_ASSERT_EQUAL_UINT32(8U, trace_len);

    /* A give that wakes a waiter: READY first, then the give. */
    host_switch();
    (void)rtos_sem_take(&sem, RTOS_WAIT_FOREVER);
    host_switch();
    trace_len = 0U;
    rtos_sem_give(&sem);
    assert_trace(0U, TR_READY, &tcb_a, 0U, 0U, 0U);
    assert_trace(1U, TR_SEM_GIVE, &sem, 0U, 0U, 0U);
    TEST_ASSERT_EQUAL_UINT32(2U, trace_len);
}

void test_trace_delays_and_same_task_switch(void)
{
    uint32_t last_wake = 0U;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    trace_len = 0U;

    /* A yield that picks the same task fires no hooks. */
    rtos_yield();
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
    TEST_ASSERT_EQUAL_UINT32(0U, trace_len);

    rtos_delay(3U);
    assert_trace(0U, TR_BLOCK, &tcb_a, 0U, 3U, RTOS_STATE_DELAYED);
    host_switch();
    assert_trace(1U, TR_SWITCHED_OUT, &tcb_a, RTOS_STATE_DELAYED, 0U, 0U);
    rtos_sched_tick();
    rtos_sched_tick();
    rtos_sched_tick();
    /* A delay ends without a TIMEOUT event. */
    assert_trace(6U, TR_READY, &tcb_a, 0U, 0U, 0U);
    TEST_ASSERT_EQUAL_UINT32(7U, trace_len);
    /* b is preempted, so it leaves READY. */
    host_switch();
    assert_trace(7U, TR_SWITCHED_OUT, &tcb_b, RTOS_STATE_READY, 0U, 0U);

    /*
     * 3 ticks have passed, so the 5-tick period blocks for 2. The host port
     * returns at once, so the hook after the wake follows the block.
     */
    trace_len = 0U;
    TEST_ASSERT_TRUE(rtos_delay_until(&last_wake, 5U));
    assert_trace(0U, TR_BLOCK, &tcb_a, 0U, 2U, RTOS_STATE_DELAYED);
    assert_trace(1U, TR_DELAY_UNTIL, 0, 5U, 5U, 1U);
    TEST_ASSERT_EQUAL_UINT32(2U, trace_len);
}

void test_trace_delay_until_miss(void)
{
    uint32_t last_wake = 0U;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    for (uint32_t i = 0U; i < 7U; i++) {
        rtos_sched_tick();
    }
    trace_len = 0U;

    /* Tick 5 has passed: no block, and wake is the missed tick. */
    TEST_ASSERT_FALSE(rtos_delay_until(&last_wake, 5U));
    assert_trace(0U, TR_DELAY_UNTIL, 0, 5U, 5U, 0U);
    TEST_ASSERT_EQUAL_UINT32(1U, trace_len);
}

void test_trace_api_results(void)
{
    rtos_sem_t sem;
    rtos_mutex_t mutex;
    rtos_queue_t q;
    uint32_t buf[1];
    uint32_t item = 0U;

    rtos_sem_init(&sem, 1U);
    rtos_mutex_init(&mutex, 0U);
    rtos_queue_init(&q, buf, 1U);
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    trace_len = 0U;

    TEST_ASSERT_TRUE(rtos_sem_take(&sem, 0U));
    TEST_ASSERT_FALSE(rtos_sem_take(&sem, 0U));
    rtos_mutex_lock(&mutex);
    rtos_mutex_unlock(&mutex);
    rtos_event_set(&tcb_a, 0x5U);
    TEST_ASSERT_EQUAL_UINT32(0x4U, rtos_event_wait(0x6U, 0U));
    TEST_ASSERT_EQUAL_UINT32(0U, rtos_event_wait(0x2U, 0U));
    TEST_ASSERT_TRUE(rtos_queue_send(&q, 7U, 0U));
    TEST_ASSERT_FALSE(rtos_queue_send(&q, 8U, 0U));
    TEST_ASSERT_TRUE(rtos_queue_recv(&q, &item, 0U));
    TEST_ASSERT_FALSE(rtos_queue_recv(&q, &item, 0U));

    assert_trace(0U, TR_SEM_TAKE, &sem, 0U, 1U, 0U);
    assert_trace(1U, TR_SEM_TAKE, &sem, 0U, 0U, 0U);
    assert_trace(2U, TR_MUTEX_LOCK, &mutex, 0U, 0U, 0U);
    assert_trace(3U, TR_MUTEX_UNLOCK, &mutex, 0U, 0U, 0U);
    assert_trace(4U, TR_EVENT_SET, &tcb_a, 0x5U, 0U, 0U);
    assert_trace(5U, TR_EVENT_WAIT, 0, 0x6U, 0U, 0x4U);
    assert_trace(6U, TR_EVENT_WAIT, 0, 0x2U, 0U, 0U);
    assert_trace(7U, TR_QUEUE_SEND, &q, 7U, 0U, 1U);
    assert_trace(8U, TR_QUEUE_SEND, &q, 8U, 0U, 0U);
    assert_trace(9U, TR_QUEUE_RECV, &q, 7U, 0U, 1U);
    assert_trace(10U, TR_QUEUE_RECV, &q, 0U, 0U, 0U);
    TEST_ASSERT_EQUAL_UINT32(11U, trace_len);
}

void test_trace_mutex_hooks_see_the_ceiling(void)
{
    rtos_mutex_t mutex;

    rtos_mutex_init(&mutex, 1U);
    make_task(&tcb_a, stack_a, 3U);
    make_task(&tcb_b, stack_b, 5U);
    start_tasks();
    trace_len = 0U;

    /* Each record holds saved_prio, then the owner's run_prio. */
    rtos_mutex_lock(&mutex);
    rtos_mutex_unlock(&mutex);
    assert_trace(0U, TR_MUTEX_LOCK, &mutex, 3U, 1U, 0U);
    assert_trace(1U, TR_MUTEX_UNLOCK, &mutex, 3U, 3U, 0U);
    TEST_ASSERT_EQUAL_UINT32(2U, trace_len);
}

void test_trace_blocking_waits_report_their_lists(void)
{
    rtos_queue_t q;
    uint32_t buf[1];
    uint32_t item = 0U;

    rtos_queue_init(&q, buf, 1U);
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    trace_len = 0U;

    (void)rtos_queue_recv(&q, &item, 4U);
    assert_trace(0U, TR_BLOCK, &tcb_a, (uint32_t)(uintptr_t)&q.recv_wait, 4U,
                 RTOS_STATE_WAITING);
    assert_trace(1U, TR_QUEUE_RECV, &q, 0U, 4U, 0U);
    host_switch();

    TEST_ASSERT_TRUE(rtos_queue_send(&q, 1U, 0U));
    trace_len = 0U;
    TEST_ASSERT_TRUE(rtos_queue_send(&q, 2U, 0U));
    TEST_ASSERT_FALSE(rtos_queue_send(&q, 3U, 0U));
    (void)rtos_queue_send(&q, 3U, 6U);
    assert_trace(1U, TR_QUEUE_SEND, &q, 3U, 0U, 0U);
    assert_trace(2U, TR_BLOCK, &tcb_b, (uint32_t)(uintptr_t)&q.send_wait, 6U,
                 RTOS_STATE_WAITING);
    assert_trace(3U, TR_QUEUE_SEND, &q, 3U, 6U, 0U);
    host_switch();

    /*
     * a woke with item 1 handed over; b is still WAITING on send. An event
     * wait blocks on no object.
     */
    (void)rtos_event_wait(0x1U, RTOS_WAIT_FOREVER);
    assert_trace(4U, TR_SWITCHED_OUT, &tcb_b, RTOS_STATE_WAITING, 0U, 0U);
    assert_trace(5U, TR_SWITCHED_IN, &tcb_a, (uint32_t)(uintptr_t)&tcb_b, 0U,
                 0U);
    assert_trace(6U, TR_BLOCK, &tcb_a, 0U, RTOS_WAIT_FOREVER,
                 RTOS_STATE_WAITING);
    TEST_ASSERT_EQUAL_UINT32(8U, trace_len);
    TEST_ASSERT_EQUAL_INT(TR_EVENT_WAIT, trace_log[7].id);
}

void test_task_self_is_zero_before_start(void)
{
    TEST_ASSERT_NULL(rtos_task_self());
    make_task(&tcb_a, stack_a, 0U);
    rtos_init(host_tasks, host_task_count);
    TEST_ASSERT_NULL(rtos_task_self());
}

void test_stack_unused_stops_at_deepest_write(void)
{
    make_task(&tcb_a, stack_a, 0U);
    rtos_init(host_tasks, host_task_count);
    TEST_ASSERT_EQUAL_UINT32(sizeof(stack_a) - 4U,
                             rtos_task_stack_unused(&tcb_a));

    /* Words 1-9 still hold the fill. */
    stack_a[10] = 0U;
    TEST_ASSERT_EQUAL_UINT32(9U * 4U, rtos_task_stack_unused(&tcb_a));

    /* The saved SP bounds the scan below a dirty word. */
    tcb_a.sp = &stack_a[6];
    TEST_ASSERT_EQUAL_UINT32(5U * 4U, rtos_task_stack_unused(&tcb_a));

    /* A smashed guard word does not count. */
    stack_a[0] = 0U;
    TEST_ASSERT_EQUAL_UINT32(5U * 4U, rtos_task_stack_unused(&tcb_a));

    EXPECT_HALT((void)rtos_task_stack_unused(&tcb_b));
    EXPECT_HALT((void)rtos_task_stack_unused(0));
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
    host_switch();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcbs[0].state);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcbs[0].state);
}

void test_delay_forever_halts(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();

    EXPECT_HALT(rtos_delay(RTOS_WAIT_FOREVER));
    TEST_ASSERT_TRUE(panic_called);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_RUNNING, tcb_a.state);
}

void test_delay_until_wakes_on_period_boundary(void)
{
    uint32_t last_wake;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();

    last_wake = rtos_tick_count();
    rtos_sched_tick();
    rtos_sched_tick();
    rtos_sched_tick();
    TEST_ASSERT_TRUE(rtos_delay_until(&last_wake, 10U));
    TEST_ASSERT_EQUAL_UINT32(10U, last_wake);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT32(7U, tcb_a.delay_ticks);
    TEST_ASSERT_EQUAL_UINT8(1U, host_switch_pending());
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);

    for (uint8_t i = 0U; i < 6U; i++) {
        rtos_sched_tick();
    }
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcb_a.state);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(10U, rtos_tick_count());
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
}

void test_delay_until_across_tick_wrap(void)
{
    uint32_t last_wake = UINT32_MAX - 2U;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    s_tick_count = UINT32_MAX - 1U;

    TEST_ASSERT_TRUE(rtos_delay_until(&last_wake, 5U));
    TEST_ASSERT_EQUAL_UINT32(2U, last_wake);
    TEST_ASSERT_EQUAL_UINT32(4U, tcb_a.delay_ticks);
    host_switch();

    for (uint8_t i = 0U; i < 3U; i++) {
        rtos_sched_tick();
    }
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcb_a.state);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(2U, rtos_tick_count());
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
}

void test_delay_until_overrun_keeps_phase_without_blocking(void)
{
    uint32_t last_wake = 0U;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    s_tick_count = 25U;

    /* Boundaries 10 and 20 have passed: both return at once. */
    TEST_ASSERT_FALSE(rtos_delay_until(&last_wake, 10U));
    TEST_ASSERT_EQUAL_UINT32(10U, last_wake);
    TEST_ASSERT_FALSE(rtos_delay_until(&last_wake, 10U));
    TEST_ASSERT_EQUAL_UINT32(20U, last_wake);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_RUNNING, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());

    TEST_ASSERT_TRUE(rtos_delay_until(&last_wake, 10U));
    TEST_ASSERT_EQUAL_UINT32(30U, last_wake);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT32(5U, tcb_a.delay_ticks);
    TEST_ASSERT_EQUAL_UINT8(1U, host_switch_pending());
}

void test_delay_until_tick_before_switch_wakes_late_once(void)
{
    uint32_t last_wake = 0U;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();

    /* SysTick taken before PendSV is skipped for the still-current task. */
    TEST_ASSERT_TRUE(rtos_delay_until(&last_wake, 4U));
    rtos_sched_tick();
    host_switch();
    for (uint8_t i = 0U; i < 3U; i++) {
        rtos_sched_tick();
    }
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_DELAYED, tcb_a.state);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(5U, rtos_tick_count());
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    host_switch();

    /* The next boundary stays at 8. */
    TEST_ASSERT_TRUE(rtos_delay_until(&last_wake, 4U));
    TEST_ASSERT_EQUAL_UINT32(8U, last_wake);
    TEST_ASSERT_EQUAL_UINT32(3U, tcb_a.delay_ticks);
}

void test_delay_until_rejects_bad_args_and_mutex_held(void)
{
    uint32_t last_wake = 0U;
    rtos_mutex_t mutex;

    make_task(&tcb_a, stack_a, 5U);
    make_task(&tcb_b, stack_b, 7U);
    rtos_mutex_init(&mutex, 1U);
    start_tasks();

    EXPECT_HALT((void)rtos_delay_until(0, 10U));
    EXPECT_HALT((void)rtos_delay_until(&last_wake, 0U));
    EXPECT_HALT((void)rtos_delay_until(&last_wake, RTOS_WAIT_FOREVER));
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_RUNNING, tcb_a.state);

    /*
     * Overrun does not block, but holding a mutex still halts. Crit must be
     * clear so the halt comes from the mutex.
     */
    s_tick_count = 20U;
    rtos_mutex_lock(&mutex);
    TEST_ASSERT_EQUAL_UINT32(0U, rtos_crit_enter());
    rtos_crit_exit(0U);
    EXPECT_HALT((void)rtos_delay_until(&last_wake, 10U));
}

void test_sem_null_pointer_halts(void)
{
    EXPECT_HALT(rtos_sem_init(0, 0U));

    EXPECT_HALT((void)rtos_sem_take(0, 0U));

    EXPECT_HALT(rtos_sem_give(0));
}

void test_mutex_null_pointer_halts(void)
{
    EXPECT_HALT(rtos_mutex_init(0, 0U));

    EXPECT_HALT(rtos_mutex_lock(0));

    EXPECT_HALT(rtos_mutex_unlock(0));
}

void test_init_after_start_halts(void)
{
    make_task(&tcb_a, stack_a, 0U);
    start_tasks();
    EXPECT_HALT(rtos_init(host_tasks, host_task_count));
}

void test_give_and_set_from_main_isr_and_task(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    rtos_init(host_tasks, host_task_count);

    /* Before start no task waits, so give only counts and set only stores. */
    rtos_sem_give(&sem);
    rtos_event_set(&tcb_b, 0x1U);
    host_in_isr = 1U;
    rtos_sem_give(&sem);
    rtos_event_set(&tcb_b, 0x2U);
    host_in_isr = 0U;
    TEST_ASSERT_EQUAL_UINT32(2U, sem.count);
    TEST_ASSERT_EQUAL_UINT32(0x3U, tcb_b.event_bits);
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());
    TEST_ASSERT_EQUAL_UINT32(0U, s_host_primask);

    host_start();
    rtos_sem_give(&sem);
    rtos_event_set(&tcb_b, 0x4U);
    TEST_ASSERT_EQUAL_UINT32(3U, sem.count);
    TEST_ASSERT_EQUAL_UINT32(0x7U, tcb_b.event_bits);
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
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);
    rtos_delay(1U);
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);

    /* A blocks forever. Alone on the list -> wait_head == A. */
    TEST_ASSERT_FALSE(rtos_sem_take(&sem, RTOS_WAIT_FOREVER));
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, sem.wait_head);

    /* Switch to C. */
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_tcb_current);

    /* One tick: B's delay ends -> switch to B. */
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_b.state);
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);

    /* B blocks forever. B is more urgent, so insert puts B ahead of A: B -> A. */
    TEST_ASSERT_FALSE(rtos_sem_take(&sem, RTOS_WAIT_FOREVER));
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_b.state);
    TEST_ASSERT_EQUAL_PTR(&tcb_b, sem.wait_head);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, tcb_b.next);

    /* Switch to C. give wakes the head. */
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_tcb_current);
    rtos_sem_give(&sem);

    /*
     * Assert:
     * - B is READY with wait_result == 1;
     * - A still WAITING with wait_result == 0;
     * - wait_head == A.
     */
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_b.state);
    TEST_ASSERT_TRUE(tcb_b.wait_result);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    TEST_ASSERT_FALSE(tcb_a.wait_result);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, sem.wait_head);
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

    /*
     * A starts (same prio as B; A was created first, so A runs first).
     * Then blocks -> wait_head == A.
     */
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
    TEST_ASSERT_FALSE(rtos_sem_take(&sem, 8U));
    TEST_ASSERT_EQUAL_PTR(&tcb_a, sem.wait_head);

    /* Switch to B. B blocks. Same prio, so B goes after A: A -> B. */
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);
    TEST_ASSERT_FALSE(rtos_sem_take(&sem, 8U));
    TEST_ASSERT_EQUAL_PTR(&tcb_a, sem.wait_head);
    TEST_ASSERT_EQUAL_PTR(&tcb_b, tcb_a.next);

    /* Switch to C. give wakes the head. */
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_tcb_current);
    rtos_sem_give(&sem);

    /* Assert: A is READY, B still WAITING, wait_head == B. */
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_b.state);
    TEST_ASSERT_EQUAL_PTR(&tcb_b, sem.wait_head);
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
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);
    rtos_delay(1U);
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);

    /*
     * A blocks on the empty sem with timeout 4.
     * A is the only waiter -> wait_head == A.
     */
    TEST_ASSERT_FALSE(rtos_sem_take(&sem, 4U));
    TEST_ASSERT_EQUAL_PTR(&tcb_a, sem.wait_head);

    /* Switch to C. */
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_tcb_current);

    /* One tick: B's delay ends (READY), A’s countdown is 3. */
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_b.state);
    TEST_ASSERT_EQUAL_UINT32(3U, tcb_a.delay_ticks);

    /* Switch to B. */
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);

    /* B blocks with RTOS_WAIT_FOREVER. B is more urgent, so the list is B -> A. */
    TEST_ASSERT_FALSE(rtos_sem_take(&sem, RTOS_WAIT_FOREVER));
    TEST_ASSERT_EQUAL_PTR(&tcb_b, sem.wait_head);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, tcb_b.next);

    /* Switch back to C. Three more ticks finish A's timeout. */
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_tcb_current);
    rtos_sched_tick();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    rtos_sched_tick();

    /*
     * Assert:
     * - A is READY with wait_result == 0 (timeout);
     * - list is only B (wait_head == B, next == NULL).
     */
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_FALSE(tcb_a.wait_result);
    TEST_ASSERT_EQUAL_PTR(&tcb_b, sem.wait_head);
    TEST_ASSERT_NULL(tcb_b.next);
}

void test_sem_give_saturates_at_max(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 0U);
    rtos_sem_init(&sem, UINT32_MAX);
    start_tasks();

    rtos_sem_give(&sem);
    TEST_ASSERT_EQUAL_UINT32(UINT32_MAX, sem.count);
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
    EXPECT_HALT(rtos_init(&task, 1U));
    TEST_ASSERT_EQUAL_UINT16(0U, s_ready_bitmap);

    memset(&tcb_a, 0, sizeof(tcb_a));
    task.stack       = stack_min;
    task.stack_bytes = sizeof(stack_min);
    rtos_init(&task, 1U);
    TEST_ASSERT_EQUAL_UINT16((uint16_t)(1U << 0), s_ready_bitmap);
}

void test_init_rejects_invalid_later_entry(void)
{
    make_task(&tcb_a, stack_a, 1U);
    make_task(&tcb_b, stack_b, RTOS_PRIO_LOWEST);
    EXPECT_HALT(rtos_init(host_tasks, host_task_count));
    TEST_ASSERT_FALSE(rtos_initialized());
}

void test_init_rejects_invalid_count_and_isr(void)
{
    make_task(&tcb_a, stack_a, 0U);
    EXPECT_HALT(rtos_init(0, 1U));
    EXPECT_HALT(rtos_init(host_tasks, 0U));
    EXPECT_HALT(rtos_init(host_tasks, 256U));
    host_in_isr = 1U;
    EXPECT_HALT(rtos_init(host_tasks, host_task_count));
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_INACTIVE, tcb_a.state);
    TEST_ASSERT_FALSE(rtos_initialized());
}

void test_init_rejects_invalid_task_storage(void)
{
    rtos_task_config_t task = { .tcb         = &tcb_a,
                                .fn          = dummy_fn,
                                .stack       = stack_a,
                                .stack_bytes = sizeof(stack_a) };
    task.tcb                = 0;
    EXPECT_HALT(rtos_init(&task, 1U));
    task.tcb = &tcb_a;
    task.fn  = 0;
    EXPECT_HALT(rtos_init(&task, 1U));
    task.fn    = dummy_fn;
    task.stack = 0;
    EXPECT_HALT(rtos_init(&task, 1U));
    task.stack = &stack_a[1];
    EXPECT_HALT(rtos_init(&task, 1U));
    task.stack       = stack_a;
    task.stack_bytes = sizeof(stack_a) - 4U;
    EXPECT_HALT(rtos_init(&task, 1U));
    task.stack_bytes = sizeof(stack_a);
    tcb_a.state      = RTOS_STATE_READY;
    EXPECT_HALT(rtos_init(&task, 1U));
    TEST_ASSERT_EQUAL_UINT16(0U, s_ready_bitmap);
    TEST_ASSERT_FALSE(rtos_initialized());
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
    TEST_ASSERT_EQUAL_PTR(&tcb_b, host_ready_head(1U));
    TEST_ASSERT_EQUAL_PTR(stack_a, tcb_a.stack_low);
    EXPECT_HALT(rtos_init(tasks, sizeof(tasks) / sizeof(tasks[0])));
    host_start();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);
    rtos_delay(1U);
    host_switch();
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
        host_switch();
        if ((i & 1U) == 0U) {
            rtos_sched_tick();
            TEST_ASSERT_FALSE(tcb_a.wait_result);
        } else {
            rtos_sem_give(&sem);
            TEST_ASSERT_TRUE(tcb_a.wait_result);
        }
        TEST_ASSERT_NULL(sem.wait_head);
        TEST_ASSERT_NULL(tcb_a.wait_head);
        host_switch();
        TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
        TEST_ASSERT_NULL(tcb_a.next);
    }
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
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);
    (void)rtos_sem_take(&sem, RTOS_WAIT_FOREVER);
    TEST_ASSERT_EQUAL_UINT8(1U, host_switch_pending());
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_b.state);

    /* ISR runs before B's pending PendSV, waking A and then current B. */
    host_in_isr = 1U;
    rtos_sem_give(&sem);
    TEST_ASSERT_EQUAL_PTR(&tcb_b, sem.wait_head);
    TEST_ASSERT_NULL(tcb_a.wait_head);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_b.state);
    rtos_sem_give(&sem);
    host_in_isr = 0U;
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_b.state);
    TEST_ASSERT_TRUE(tcb_a.wait_result);
    TEST_ASSERT_TRUE(tcb_b.wait_result);
    TEST_ASSERT_EQUAL_UINT8(1U, host_switch_pending());
    TEST_ASSERT_NULL(sem.wait_head);
    TEST_ASSERT_NULL(tcb_b.wait_head);
    TEST_ASSERT_EQUAL_UINT32(0U, sem.count);
    TEST_ASSERT_EQUAL_PTR(&tcb_c, host_ready_head(1U));

    /* C was ready first. Rotate twice to expose lost or duplicate entries. */
    host_switch();
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_tcb_current);
    for (unsigned i = 0U; i < 2U; i++) {
        rtos_yield();
        host_switch();
        TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
        rtos_yield();
        host_switch();
        TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);
        rtos_yield();
        host_switch();
        TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_tcb_current);
    }
    TEST_ASSERT_NULL(sem.wait_head);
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
    host_switch();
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
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);
}

void test_event_wait_takes_pending_bits_without_blocking(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();

    rtos_event_set(&tcb_a, 0x5U);
    TEST_ASSERT_EQUAL_UINT32(0x1U, rtos_event_wait(0x3U, 10U));
    TEST_ASSERT_EQUAL_UINT32(0x4U, tcb_a.event_bits);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_RUNNING, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());

    /* Try-once with no match. */
    TEST_ASSERT_EQUAL_UINT32(0U, rtos_event_wait(0x2U, 0U));
    TEST_ASSERT_EQUAL_UINT32(0x4U, tcb_a.event_bits);
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());
}

void test_event_set_wakes_on_any_bit_and_clears_matched(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();

    (void)rtos_event_wait(0x3U, RTOS_WAIT_FOREVER);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    TEST_ASSERT_NULL(tcb_a.wait_head);
    TEST_ASSERT_EQUAL_UINT8(1U, host_switch_pending());
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);

    /* A bit outside the mask is kept but does not wake. */
    rtos_event_set(&tcb_a, 0x4U);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());

    rtos_event_set(&tcb_a, 0x6U);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_TRUE(tcb_a.wait_result);
    TEST_ASSERT_EQUAL_UINT32(0x2U, tcb_a.wait_arg);
    TEST_ASSERT_EQUAL_UINT32(0x4U, tcb_a.event_bits);
    TEST_ASSERT_EQUAL_UINT8(1U, host_switch_pending());
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
}

void test_event_set_less_urgent_waiter_does_not_preempt(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    make_task(&tcb_c, stack_c, 14U); /* runs while A and B block */
    start_tasks();

    /* A sleeps, B waits for an event, A wakes and sets B's bit. */
    rtos_delay(1U);
    host_switch();
    (void)rtos_event_wait(0x1U, RTOS_WAIT_FOREVER);
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_tcb_current);
    rtos_sched_tick();
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
    rtos_event_set(&tcb_b, 0x1U);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_b.state);
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());
    TEST_ASSERT_EQUAL_PTR(&tcb_b, host_ready_head(1U));
}

void test_event_isr_set_before_switch_requeues_waiter(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();

    (void)rtos_event_wait(0x8U, 3U);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
    host_in_isr = 1U;
    rtos_event_set(&tcb_a, 0x8U);
    host_in_isr = 0U;
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT32(0x8U, tcb_a.wait_arg);
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.event_bits);

    /* PendSV must not queue A twice. */
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
    TEST_ASSERT_NULL(host_ready_head(0U));
}

void test_event_wait_timeout_returns_without_queue(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();

    (void)rtos_event_wait(0x1U, 2U);
    host_switch();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_FALSE(tcb_a.wait_result);
    TEST_ASSERT_NULL(tcb_a.wait_head);

    /* A late set only records the bit. */
    rtos_event_set(&tcb_a, 0x1U);
    TEST_ASSERT_EQUAL_UINT32(0x1U, tcb_a.event_bits);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, host_ready_head(0U));
}

void test_event_set_does_not_wake_sem_waiter(void)
{
    rtos_sem_t sem;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_sem_init(&sem, 0U);
    start_tasks();

    (void)rtos_sem_take(&sem, RTOS_WAIT_FOREVER);
    host_switch();
    tcb_a.wait_arg = 0x1U; /* stale mask from an earlier event wait */
    rtos_event_set(&tcb_a, 0x1U);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, sem.wait_head);
    TEST_ASSERT_EQUAL_UINT32(0x1U, tcb_a.event_bits);
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());
}

void test_event_rejects_bad_args_and_context(void)
{
    rtos_mutex_t mutex;

    make_task(&tcb_a, stack_a, 5U);
    make_task(&tcb_b, stack_b, 7U);
    rtos_mutex_init(&mutex, 1U);
    start_tasks();

    EXPECT_HALT((void)rtos_event_wait(0U, 1U));
    EXPECT_HALT(rtos_event_set(0, 0x1U));
    rtos_host_crit_reset();
    EXPECT_HALT(rtos_event_set(&tcb_c, 0x1U)); /* not in the task table */
    rtos_host_crit_reset();
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_b.event_bits);

    /* With a mutex held, a match or try-once is fine; a wait halts. */
    rtos_mutex_lock(&mutex);
    rtos_event_set(&tcb_a, 0x1U);
    TEST_ASSERT_EQUAL_UINT32(0x1U, rtos_event_wait(0x1U, 4U));
    TEST_ASSERT_EQUAL_UINT32(0U, rtos_event_wait(0x1U, 0U));
    EXPECT_HALT((void)rtos_event_wait(0x1U, 4U));
}

void test_queue_try_send_recv_keeps_order_across_wrap(void)
{
    rtos_queue_t q;
    uint32_t buf[3];
    uint32_t item = 0U;

    make_task(&tcb_a, stack_a, 0U);
    rtos_queue_init(&q, buf, 3U);
    start_tasks();

    TEST_ASSERT_TRUE(rtos_queue_send(&q, 1U, 0U));
    TEST_ASSERT_TRUE(rtos_queue_send(&q, 2U, 0U));
    TEST_ASSERT_TRUE(rtos_queue_send(&q, 3U, 0U));
    TEST_ASSERT_FALSE(rtos_queue_send(&q, 4U, 0U));
    TEST_ASSERT_EQUAL_UINT8(3U, rtos_queue_count(&q));
    TEST_ASSERT_EQUAL_UINT8(0U, rtos_queue_space(&q));

    TEST_ASSERT_TRUE(rtos_queue_recv(&q, &item, 0U));
    TEST_ASSERT_EQUAL_UINT32(1U, item);
    TEST_ASSERT_TRUE(rtos_queue_recv(&q, &item, 0U));
    TEST_ASSERT_EQUAL_UINT32(2U, item);

    /* Tail wraps to slot 0 and 1 while head is at slot 2. */
    TEST_ASSERT_TRUE(rtos_queue_send(&q, 5U, 0U));
    /* Refilling below the old peak leaves it. */
    TEST_ASSERT_EQUAL_UINT8(3U, rtos_queue_peak(&q));
    TEST_ASSERT_TRUE(rtos_queue_send(&q, 6U, 0U));
    TEST_ASSERT_EQUAL_UINT32(5U, buf[0]);
    TEST_ASSERT_EQUAL_UINT32(6U, buf[1]);

    TEST_ASSERT_TRUE(rtos_queue_recv(&q, &item, 0U));
    TEST_ASSERT_EQUAL_UINT32(3U, item);
    TEST_ASSERT_TRUE(rtos_queue_recv(&q, &item, 0U));
    TEST_ASSERT_EQUAL_UINT32(5U, item);
    TEST_ASSERT_TRUE(rtos_queue_recv(&q, &item, 0U));
    TEST_ASSERT_EQUAL_UINT32(6U, item);
    TEST_ASSERT_EQUAL_UINT8(0U, rtos_queue_count(&q));
    TEST_ASSERT_EQUAL_UINT8(3U, rtos_queue_space(&q));
    /* Draining keeps the peak. */
    TEST_ASSERT_EQUAL_UINT8(3U, rtos_queue_peak(&q));

    item = 99U;
    TEST_ASSERT_FALSE(rtos_queue_recv(&q, &item, 0U));
    TEST_ASSERT_EQUAL_UINT32(99U, item);
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());
}

void test_queue_send_hands_item_to_most_urgent_receiver(void)
{
    rtos_queue_t q;
    uint32_t buf[2];
    uint32_t item;

    make_task(&tcb_a, stack_a, 2U);
    make_task(&tcb_b, stack_b, 1U);
    make_task(&tcb_c, stack_c, 3U);
    rtos_queue_init(&q, buf, 2U);
    start_tasks();

    /* B then A wait on the empty queue; C runs. */
    (void)rtos_queue_recv(&q, &item, RTOS_WAIT_FOREVER);
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
    (void)rtos_queue_recv(&q, &item, 5U);
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_tcb_current);
    TEST_ASSERT_EQUAL_PTR(&tcb_b, q.recv_wait);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, tcb_b.next);
    TEST_ASSERT_EQUAL_PTR(&q.recv_wait, tcb_a.wait_head);

    /* An event set leaves a queue waiter alone. */
    tcb_b.wait_arg = 0x1U;
    rtos_event_set(&tcb_b, 0x1U);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_b.state);

    /* The ISR's item bypasses the ring and goes to B. */
    host_in_isr = 1U;
    TEST_ASSERT_TRUE(rtos_queue_send(&q, 0xAAU, 0U));
    host_in_isr = 0U;
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_b.state);
    TEST_ASSERT_TRUE(tcb_b.wait_result);
    TEST_ASSERT_EQUAL_UINT32(0xAAU, tcb_b.wait_arg);
    TEST_ASSERT_NULL(tcb_b.wait_head);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, q.recv_wait);
    TEST_ASSERT_EQUAL_UINT8(0U, q.count);
    TEST_ASSERT_EQUAL_UINT8(0U, rtos_queue_peak(&q));
    TEST_ASSERT_EQUAL_UINT8(1U, host_switch_pending());

    /* The next send goes to A, which then stops counting down. */
    TEST_ASSERT_TRUE(rtos_queue_send(&q, 0xBBU, 0U));
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_EQUAL_UINT32(0xBBU, tcb_a.wait_arg);
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.delay_ticks);
    TEST_ASSERT_NULL(q.recv_wait);
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);
}

void test_queue_recv_moves_blocked_sender_item_into_ring(void)
{
    rtos_queue_t q;
    uint32_t buf[2];
    uint32_t item = 0U;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    rtos_queue_init(&q, buf, 2U);
    start_tasks();

    /* A fills the ring, then waits to send a third item; B runs. */
    TEST_ASSERT_TRUE(rtos_queue_send(&q, 1U, 0U));
    TEST_ASSERT_TRUE(rtos_queue_send(&q, 2U, 0U));
    (void)rtos_queue_send(&q, 3U, RTOS_WAIT_FOREVER);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_WAITING, tcb_a.state);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, q.send_wait);
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);

    /* B's receive frees a slot and A's item fills it at the tail. */
    TEST_ASSERT_TRUE(rtos_queue_recv(&q, &item, 0U));
    TEST_ASSERT_EQUAL_UINT32(1U, item);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_TRUE(tcb_a.wait_result);
    TEST_ASSERT_NULL(q.send_wait);
    TEST_ASSERT_EQUAL_UINT8(2U, q.count);
    TEST_ASSERT_EQUAL_UINT8(1U, host_switch_pending());

    TEST_ASSERT_TRUE(rtos_queue_recv(&q, &item, 0U));
    TEST_ASSERT_EQUAL_UINT32(2U, item);
    TEST_ASSERT_TRUE(rtos_queue_recv(&q, &item, 0U));
    TEST_ASSERT_EQUAL_UINT32(3U, item);
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
}

void test_queue_timeouts_unlink_sender_and_receiver(void)
{
    rtos_queue_t q;
    uint32_t buf[1];
    uint32_t item;

    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    make_task(&tcb_c, stack_c, 14U);
    rtos_queue_init(&q, buf, 1U);
    start_tasks();

    /* A waits to receive, 2 ticks. */
    (void)rtos_queue_recv(&q, &item, 2U);
    host_switch();
    rtos_sched_tick();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_FALSE(tcb_a.wait_result);
    TEST_ASSERT_NULL(q.recv_wait);
    TEST_ASSERT_NULL(tcb_a.wait_head);

    /* A late send stores the item in the ring. */
    TEST_ASSERT_TRUE(rtos_queue_send(&q, 7U, 0U));
    TEST_ASSERT_EQUAL_UINT8(1U, q.count);
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);

    /* On the full ring, A waits to send, 1 tick. */
    (void)rtos_queue_send(&q, 8U, 1U);
    host_switch();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_a.state);
    TEST_ASSERT_FALSE(tcb_a.wait_result);
    TEST_ASSERT_NULL(q.send_wait);
    TEST_ASSERT_EQUAL_UINT8(1U, q.count);
    TEST_ASSERT_EQUAL_UINT32(7U, buf[0]);
}

void test_queue_send_from_main_and_isr(void)
{
    rtos_queue_t q;
    uint32_t buf[2];

    make_task(&tcb_a, stack_a, 0U);
    rtos_queue_init(&q, buf, 2U);
    rtos_init(host_tasks, host_task_count);

    /* Before start no task waits, so a send only stores. */
    TEST_ASSERT_TRUE(rtos_queue_send(&q, 1U, 0U));
    host_in_isr = 1U;
    TEST_ASSERT_TRUE(rtos_queue_send(&q, 2U, 0U));
    TEST_ASSERT_FALSE(rtos_queue_send(&q, 3U, 0U));
    host_in_isr = 0U;
    TEST_ASSERT_EQUAL_UINT8(2U, q.count);
    TEST_ASSERT_EQUAL_UINT8(0U, host_switch_pending());
    TEST_ASSERT_EQUAL_UINT32(0U, s_host_primask);

    /* Only the running task may pass a timeout. */
    EXPECT_HALT((void)rtos_queue_send(&q, 3U, 1U));
    rtos_host_crit_reset();
    host_start();
    host_in_isr = 1U;
    EXPECT_HALT((void)rtos_queue_send(&q, 3U, 1U));
    rtos_host_crit_reset();
    EXPECT_HALT((void)rtos_queue_recv(&q, buf, 0U));
    rtos_host_crit_reset();
    host_in_isr = 0U;
    TEST_ASSERT_EQUAL_UINT8(2U, q.count);
}

void test_queue_rejects_bad_args_and_blocking_rules(void)
{
    rtos_queue_t q;
    rtos_mutex_t mutex;
    uint32_t buf[1];
    uint32_t item;

    EXPECT_HALT(rtos_queue_init(0, buf, 1U));
    EXPECT_HALT(rtos_queue_init(&q, 0, 1U));
    EXPECT_HALT(rtos_queue_init(&q, buf, 0U));

    make_task(&tcb_a, stack_a, 5U);
    make_task(&tcb_b, stack_b, 7U);
    rtos_queue_init(&q, buf, 1U);
    rtos_mutex_init(&mutex, 1U);
    start_tasks();

    EXPECT_HALT((void)rtos_queue_send(0, 1U, 0U));
    rtos_host_crit_reset();
    EXPECT_HALT((void)rtos_queue_recv(0, &item, 0U));
    rtos_host_crit_reset();
    EXPECT_HALT((void)rtos_queue_recv(&q, 0, 0U));
    rtos_host_crit_reset();
    EXPECT_HALT((void)rtos_queue_count(0));
    EXPECT_HALT((void)rtos_queue_space(0));
    EXPECT_HALT((void)rtos_queue_peak(0));

    /* With a mutex held, a try is fine; a wait halts. */
    rtos_mutex_lock(&mutex);
    TEST_ASSERT_FALSE(rtos_queue_recv(&q, &item, 0U));
    EXPECT_HALT((void)rtos_queue_recv(&q, &item, 4U));
    rtos_host_crit_reset();
    TEST_ASSERT_TRUE(rtos_queue_send(&q, 1U, 4U)); /* a free slot, no wait */
    TEST_ASSERT_FALSE(rtos_queue_send(&q, 2U, 0U));
    EXPECT_HALT((void)rtos_queue_send(&q, 2U, 4U));
    rtos_host_crit_reset();
    rtos_mutex_unlock(&mutex);

    /* Inside crit, a wait halts. */
    (void)rtos_crit_enter();
    EXPECT_HALT((void)rtos_queue_send(&q, 2U, 4U));
    TEST_ASSERT_EQUAL_PTR(0, q.send_wait);
}

/* Assert tcb's watchdog expired and the tick halted with a crash record. */
static void assert_wdg_expired(const rtos_tcb_t *tcb)
{
    TEST_ASSERT_EQUAL_UINT32(1U, crash_count);
    TEST_ASSERT_EQUAL_UINT32(CRASH_FAULT_RTOS_WDG, crash_type);
    TEST_ASSERT_EQUAL_UINT32((uint32_t)(uintptr_t)tcb, crash_aux);
    TEST_ASSERT_EQUAL_UINT32(0U, tcb->wdg_remaining);
    /* Halted inside the tick's critical section. */
    TEST_ASSERT_EQUAL_UINT32(1U, s_host_primask);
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
    TEST_ASSERT_EQUAL_UINT32(0U, crash_count);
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
    TEST_ASSERT_EQUAL_UINT32(0U, crash_count);
    EXPECT_HALT(rtos_sched_tick());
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
    TEST_ASSERT_EQUAL_UINT32(0U, crash_count);
    rtos_sched_tick();
    rtos_sched_tick();
    EXPECT_HALT(rtos_sched_tick());
    assert_wdg_expired(&tcb_a);
}

void test_wdg_starved_ready_task_expires(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    rtos_wdg_start(&tcb_b, 1U);
    EXPECT_HALT(rtos_sched_tick());
    assert_wdg_expired(&tcb_b);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
    TEST_ASSERT_EQUAL_UINT8(RTOS_STATE_READY, tcb_b.state);
}

void test_wdg_counts_before_pending_delay_switch(void)
{
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    rtos_wdg_start(&tcb_a, 1U);
    rtos_delay(1U);
    EXPECT_HALT(rtos_sched_tick());
    assert_wdg_expired(&tcb_a);
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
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
    host_switch();
    EXPECT_HALT(rtos_sched_tick());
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
    host_switch();
    EXPECT_HALT(rtos_sched_tick());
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
    host_switch();
    EXPECT_HALT(rtos_sched_tick());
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
    host_switch();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(3U, tcb_a.wdg_remaining);
    host_switch();
    (void)rtos_sem_take(&sem, RTOS_WAIT_FOREVER);
    host_switch();
    host_in_isr = 1U;
    rtos_sem_give(&sem);
    host_in_isr = 0U;
    TEST_ASSERT_EQUAL_UINT32(3U, tcb_a.wdg_remaining);
    host_switch();
    rtos_wdg_feed();
    TEST_ASSERT_EQUAL_UINT32(4U, tcb_a.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(0U, crash_count);
}

void test_wdg_yield_and_preemption_do_not_feed(void)
{
    make_task(&tcb_a, stack_a, 1U);
    make_task(&tcb_b, stack_b, 1U);
    make_task(&tcb_c, stack_c, 0U);
    start_tasks();
    rtos_delay(1U);
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_a, g_rtos_tcb_current);
    rtos_wdg_start(&tcb_a, 3U);
    rtos_yield();
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_b, g_rtos_tcb_current);
    rtos_sched_tick();
    host_switch();
    TEST_ASSERT_EQUAL_PTR(&tcb_c, g_rtos_tcb_current);
    TEST_ASSERT_EQUAL_UINT32(2U, tcb_a.wdg_remaining);
    rtos_sched_tick();
    EXPECT_HALT(rtos_sched_tick());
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
    TEST_ASSERT_EQUAL_UINT32(0U, crash_count);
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
    TEST_ASSERT_EQUAL_UINT32(0U, crash_count);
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
    TEST_ASSERT_EQUAL_UINT32(0U, crash_count);
    rtos_wdg_start(&tcb_a, 1U);
    EXPECT_HALT(rtos_sched_tick());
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
    host_switch();
    host_in_isr  = 1U;
    uint32_t key = rtos_crit_enter();
    rtos_wdg_start(&tcb_a, 2U);
    TEST_ASSERT_EQUAL_UINT32(1U, s_host_primask);
    rtos_sem_give(&sem);
    rtos_crit_exit(key);
    host_in_isr = 0U;
    TEST_ASSERT_EQUAL_UINT32(2U, tcb_a.wdg_remaining);
    rtos_sched_tick(); /* ready, not yet scheduled */
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.wdg_remaining);
    host_switch();
    rtos_wdg_feed();
    rtos_sched_tick();
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(0U, crash_count);
    TEST_ASSERT_EQUAL_UINT32(0U, s_host_primask);
}

void test_wdg_start_rejects_invalid_task_or_zero_period(void)
{
    make_task(&tcb_a, stack_a, 0U);
    EXPECT_HALT(rtos_wdg_start(0, 3U));
    rtos_tcb_t invalid = { 0 };
    EXPECT_HALT(rtos_wdg_start(&invalid, 3U));
    EXPECT_HALT(rtos_wdg_start(&tcb_a, 3U)); /* before kernel init */
    rtos_init(host_tasks, host_task_count);
    /* inactive TCB after kernel init */
    EXPECT_HALT(rtos_wdg_start(&invalid, 3U));
    EXPECT_HALT(rtos_wdg_start(&tcb_a, 0U));
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.wdg_period);
    TEST_ASSERT_EQUAL_UINT32(0U, tcb_a.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(1U, s_host_primask);
}

void test_wdg_zero_period_does_not_change_armed_watchdog(void)
{
    make_task(&tcb_a, stack_a, 0U);
    start_tasks();
    rtos_wdg_start(&tcb_a, 2U);
    rtos_sched_tick();
    EXPECT_HALT(rtos_wdg_start(&tcb_a, 0U));
    TEST_ASSERT_EQUAL_UINT32(2U, tcb_a.wdg_period);
    TEST_ASSERT_EQUAL_UINT32(1U, tcb_a.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(1U, s_host_primask);
}

void test_wdg_stop_rejects_invalid_task(void)
{
    make_task(&tcb_a, stack_a, 0U);
    EXPECT_HALT(rtos_wdg_stop(&tcb_a)); /* before kernel init */
    start_tasks();
    EXPECT_HALT(rtos_wdg_stop(0));
    rtos_tcb_t invalid = { 0 };
    EXPECT_HALT(rtos_wdg_stop(&invalid));
    TEST_ASSERT_EQUAL_UINT32(1U, s_host_primask);
}

void test_wdg_feed_rejects_isr_and_nonrunning_context(void)
{
    EXPECT_HALT(rtos_wdg_feed());
    reset_fixture();
    make_task(&tcb_a, stack_a, 0U);
    make_task(&tcb_b, stack_b, 1U);
    start_tasks();
    rtos_wdg_start(&tcb_a, 3U);
    rtos_sched_tick();
    host_in_isr = 1U;
    EXPECT_HALT(rtos_wdg_feed());
    host_in_isr = 0U;
    TEST_ASSERT_EQUAL_UINT32(2U, tcb_a.wdg_remaining);
    rtos_host_crit_reset(); /* the halt above left crit held */
    rtos_delay(1U); /* current task is no longer RUNNING before PendSV */
    EXPECT_HALT(rtos_wdg_feed());
    TEST_ASSERT_EQUAL_UINT32(2U, tcb_a.wdg_remaining);
    TEST_ASSERT_EQUAL_UINT32(1U, s_host_primask);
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
    host_start();
    EXPECT_HALT(rtos_sched_tick());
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
    EXPECT_HALT(rtos_sched_tick());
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
    RUN_TEST(test_tick_count_counts_every_tick_and_wraps);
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
    RUN_TEST(test_stack_sp_below_stack_reports_overflow);
    RUN_TEST(test_stack_guard_corrupt_on_incoming_task_reports_it);
    RUN_TEST(test_task_info_lists_table_then_idle);
    RUN_TEST(test_task_info_reports_waits);
    RUN_TEST(test_task_self_is_zero_before_start);
    RUN_TEST(test_trace_switch_block_timeout_and_wake);
    RUN_TEST(test_trace_delays_and_same_task_switch);
    RUN_TEST(test_trace_delay_until_miss);
    RUN_TEST(test_trace_api_results);
    RUN_TEST(test_trace_mutex_hooks_see_the_ceiling);
    RUN_TEST(test_trace_blocking_waits_report_their_lists);
    RUN_TEST(test_stack_unused_stops_at_deepest_write);
    RUN_TEST(test_tick_scan_many_tasks);
    RUN_TEST(test_delay_forever_halts);
    RUN_TEST(test_delay_until_wakes_on_period_boundary);
    RUN_TEST(test_delay_until_across_tick_wrap);
    RUN_TEST(test_delay_until_overrun_keeps_phase_without_blocking);
    RUN_TEST(test_delay_until_tick_before_switch_wakes_late_once);
    RUN_TEST(test_delay_until_rejects_bad_args_and_mutex_held);
    RUN_TEST(test_sem_null_pointer_halts);
    RUN_TEST(test_mutex_null_pointer_halts);
    RUN_TEST(test_init_after_start_halts);
    RUN_TEST(test_give_and_set_from_main_isr_and_task);
    RUN_TEST(test_sem_urgent_waiter_wakes_first);
    RUN_TEST(test_sem_same_prio_waiters_fifo);
    RUN_TEST(test_sem_timeout_unlinks_non_head);
    RUN_TEST(test_sem_give_saturates_at_max);
    RUN_TEST(test_init_rejects_stack_below_min_size);
    RUN_TEST(test_init_rejects_invalid_later_entry);
    RUN_TEST(test_init_rejects_invalid_count_and_isr);
    RUN_TEST(test_init_rejects_invalid_task_storage);
    RUN_TEST(test_init_accepts_const_table_and_rejects_second_init);
    RUN_TEST(test_shared_queue_link_survives_repeated_wait_and_wake);
    RUN_TEST(test_isr_wake_before_switch_preserves_shared_queues);
    RUN_TEST(test_nested_mutex_restores_priority_and_preempts_on_final_unlock);
    RUN_TEST(test_event_wait_takes_pending_bits_without_blocking);
    RUN_TEST(test_event_set_wakes_on_any_bit_and_clears_matched);
    RUN_TEST(test_event_set_less_urgent_waiter_does_not_preempt);
    RUN_TEST(test_event_isr_set_before_switch_requeues_waiter);
    RUN_TEST(test_event_wait_timeout_returns_without_queue);
    RUN_TEST(test_event_set_does_not_wake_sem_waiter);
    RUN_TEST(test_event_rejects_bad_args_and_context);
    RUN_TEST(test_queue_try_send_recv_keeps_order_across_wrap);
    RUN_TEST(test_queue_send_hands_item_to_most_urgent_receiver);
    RUN_TEST(test_queue_recv_moves_blocked_sender_item_into_ring);
    RUN_TEST(test_queue_timeouts_unlink_sender_and_receiver);
    RUN_TEST(test_queue_send_from_main_and_isr);
    RUN_TEST(test_queue_rejects_bad_args_and_blocking_rules);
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
