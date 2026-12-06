#include "unity.h"

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rtos_event.h"
#include "rtos_mutex.h"
#include "rtos_queue.h"
#include "rtos_sem.h"
#include "rtos_task.h"

/*
 * Randomized invariant test for the preemptive scheduler.
 *
 * rtos_sched.c skips some checks because the scheduler's own invariants
 * rule them out (empty ready bitmap, empty FIFO, null FIFO link). This test
 * backs those comments up. Each scenario builds a random task set, then
 * plays random legal events in random order:
 *   - a task call: delay, yield, sem take / give, mutex lock / unlock,
 *     event wait / set, queue send / receive
 *   - SysTick
 *   - an ISR calling rtos_sem_give, rtos_event_set, or a try-once
 *     rtos_queue_send
 *   - PendSV, when a switch is pending
 * After every event it checks the kernel's structural invariants. Any
 * system_panic() or broken invariant fails with the seed, step and event,
 * so the failure replays deterministically.
 *
 * Host setup mirrors rtos_test: unit/stubs shadow the target headers and
 * the production .c files are included directly. Each event runs to
 * completion, as on the target, where kernel code runs inside a crit.
 */

#ifndef FUZZ_SCENARIOS
#define FUZZ_SCENARIOS 2000U
#endif
#ifndef FUZZ_STEPS
#define FUZZ_STEPS 2000U
#endif

#define MAX_USER_TASKS 6U
#define MAX_TASKS      (MAX_USER_TASKS + 1U) /* plus idle */
#define SEM_COUNT      2U
#define MUTEX_COUNT    3U
#define QUEUE_COUNT    2U
#define QUEUE_DEPTH    3U
#define STACK_WORDS    32U

static uint32_t host_in_isr;
static uint8_t s_switch_pending;

#include "rtos_crit.h"
#include "system.h"

#include "rtos_sched.c"
#include "rtos_task.c"
#include "rtos_sem.c"
#include "rtos_mutex.c"
#include "rtos_event.c"
#include "rtos_queue.c"

ATTR_NORETURN static void fail(const char *what);

/* Legal usage never halts, so any panic is a kernel bug. */
void system_panic(void)
{
    fail("system_panic");
}

/* Legal usage never overflows a stack, so a crash capture is a kernel bug. */
void crash_dump_save(const uint32_t *frame,
                     uint32_t exc_return,
                     uint32_t fault_type,
                     uint32_t aux)
{
    (void)frame;
    (void)exc_return;
    (void)fault_type;
    (void)aux;
    fail("crash_dump_save");
}

/*
 * ------------------------------------------------------------------------
 * Host port
 * ----------------------------------------------------------------------
 */

static jmp_buf start_jmp;

void rtos_port_stack_init(rtos_tcb_t *tcb,
                          void (*fn)(void *),
                          void *arg,
                          void *stack,
                          uint32_t stack_bytes)
{
    (void)fn;
    (void)arg;
    /* Leave room for the 16-word frame, like the M0+ port. */
    tcb->sp = (uint32_t *)(void *)((uint8_t *)stack + stack_bytes) - 16;
}

void rtos_port_pend_switch(void)
{
    s_switch_pending = 1U;
}

/* rtos_start ends here: pend the first switch and return to the scenario. */
void rtos_port_start(void)
{
    s_switch_pending = 1U;
    longjmp(start_jmp, 1);
}

void rtos_port_idle(void) {}

uint32_t rtos_port_in_isr(void)
{
    return host_in_isr;
}

/*
 * ------------------------------------------------------------------------
 * Scenario state
 * ----------------------------------------------------------------------
 */

static rtos_tcb_t user_tcbs[MAX_USER_TASKS];
static uint32_t user_stacks[MAX_USER_TASKS][STACK_WORDS]
    __attribute__((aligned(8)));
static rtos_task_config_t task_table[MAX_USER_TASKS];
static rtos_sem_t sems[SEM_COUNT];
static rtos_mutex_t mutexes[MUTEX_COUNT];
static rtos_queue_t queues[QUEUE_COUNT];
static uint32_t queue_bufs[QUEUE_COUNT][QUEUE_DEPTH];

/* Every TCB the scheduler knows: user tasks, then idle. */
static rtos_tcb_t *all_tasks[MAX_TASKS];
static uint32_t task_count;

/* Failure context. */
static uint32_t cur_seed;
static uint32_t cur_step;
static const char *cur_event;

/* How often each event ran, to make sure the run covered all of them. */
enum event {
    EV_PENDSV,
    EV_SYSTICK,
    EV_ISR_GIVE,
    EV_DELAY,
    EV_YIELD,
    EV_SEM_TAKE,
    EV_SEM_GIVE,
    EV_MUTEX_LOCK,
    EV_MUTEX_UNLOCK,
    EV_ISR_EVENT_SET,
    EV_EVENT_WAIT,
    EV_EVENT_SET,
    EV_ISR_QUEUE_SEND,
    EV_QUEUE_SEND,
    EV_QUEUE_RECV,
    EV_COUNT
};
static const char *const event_names[EV_COUNT] = {
    "PendSV",         "SysTick",         "ISR sem give",
    "task delay",     "task yield",      "task sem take",
    "task sem give",  "task mutex lock", "task mutex unlock",
    "ISR event set",  "task event wait", "task event set",
    "ISR queue send", "task queue send", "task queue recv",
};
static unsigned long event_runs[EV_COUNT];

/*
 * Fail the test with the seed, step and last event so the run can be replayed.
 */
static void fail(const char *what)
{
    static char msg[160];

    snprintf(msg, sizeof(msg), "seed %u, step %u, after %s: %s",
             (unsigned)cur_seed, (unsigned)cur_step,
             cur_event != 0 ? cur_event : "setup", what);
    TEST_FAIL_MESSAGE(msg);
    abort(); /* not reached: TEST_FAIL_MESSAGE longjmps out */
}

#define EXPECT(cond, what) \
    do {                   \
        if (!(cond)) {     \
            fail(what);    \
        }                  \
    } while (0)

/* xorshift32: small, deterministic per seed. */
static uint32_t rng_state;

/* Next pseudo-random value in [0, n). */
static uint32_t rnd(uint32_t n)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state % n;
}

/* Task entry that never runs on the host. */
static void dummy_fn(void *arg)
{
    (void)arg;
}

/* Index of tcb in all_tasks, or -1. */
static int task_index(const rtos_tcb_t *tcb)
{
    for (uint32_t i = 0U; i < task_count; i++) {
        if (all_tasks[i] == tcb) {
            return (int)i;
        }
    }
    return -1;
}

/*
 * ------------------------------------------------------------------------
 * Invariants
 * ----------------------------------------------------------------------
 */

/*
 * Bitmap matches the FIFOs; each FIFO is circular and holds READY tasks of
 * its own priority. Counts FIFO memberships into in_ready.
 */
static void check_ready_fifos(uint32_t in_ready[MAX_TASKS])
{
    for (uint8_t prio = 0U; prio < RTOS_PRIO_COUNT; prio++) {
        const uint8_t bit_set  = (s_ready_bitmap >> prio) & 1U;
        rtos_tcb_t *const tail = s_ready_fifo_tail[prio];
        const rtos_tcb_t *node = tail;
        uint32_t length        = 0U;

        EXPECT(bit_set == (tail != 0), "bitmap bit disagrees with FIFO tail");
        if (tail == 0) {
            continue;
        }
        do {
            node = node->next;
            EXPECT(node != 0, "ready FIFO link is null");
            EXPECT(task_index(node) >= 0, "unknown TCB in ready FIFO");
            EXPECT(node->state == RTOS_STATE_READY,
                   "ready FIFO task not READY");
            EXPECT(node->run_prio == prio, "task in wrong priority FIFO");
            in_ready[task_index(node)]++;
            EXPECT(++length <= task_count, "ready FIFO does not close");
        } while (node != tail);
    }
}

/*
 * One wait queue holds WAITING tasks that point back at it, most urgent
 * first. Counts queue memberships into in_wait.
 */
static void check_wait_queue(rtos_tcb_t *const *head,
                             uint32_t in_wait[MAX_TASKS])
{
    uint8_t prev_prio = RTOS_PRIO_HIGHEST;
    uint32_t length   = 0U;

    for (const rtos_tcb_t *node = *head; node != 0; node = node->next) {
        EXPECT(task_index(node) >= 0, "unknown TCB in wait queue");
        EXPECT(node->state == RTOS_STATE_WAITING, "waiter not WAITING");
        EXPECT(node->wait_head == head,
               "waiter's wait_head points at another queue");
        EXPECT(node->run_prio >= prev_prio, "wait queue out of prio order");
        prev_prio = node->run_prio;
        in_wait[task_index(node)]++;
        EXPECT(++length <= task_count, "wait queue has a cycle");
    }
}

/*
 * Every semaphore and queue wait queue. Receivers wait only on an empty
 * ring and senders only on a full one, so ring order stays send order.
 */
static void check_wait_queues(uint32_t in_wait[MAX_TASKS])
{
    for (uint32_t s = 0U; s < SEM_COUNT; s++) {
        check_wait_queue(&sems[s].wait_head, in_wait);
    }
    for (uint32_t i = 0U; i < QUEUE_COUNT; i++) {
        const rtos_queue_t *q = &queues[i];

        EXPECT(q->count <= q->depth && q->head < q->depth,
               "queue ring index out of range");
        EXPECT(q->recv_wait == 0 || q->count == 0U,
               "receiver waits on a non-empty queue");
        EXPECT(q->send_wait == 0 || q->count == q->depth,
               "sender waits on a queue with a free slot");
        check_wait_queue(&q->recv_wait, in_wait);
        check_wait_queue(&q->send_wait, in_wait);
    }
}

/*
 * Each state matches where the task is linked. A task is never in two
 * places: ready FIFOs and wait queues share tcb->next.
 */
static void check_task_states(const uint32_t in_ready[MAX_TASKS],
                              const uint32_t in_wait[MAX_TASKS])
{
    for (uint32_t i = 0U; i < task_count; i++) {
        const rtos_tcb_t *tcb = all_tasks[i];

        EXPECT(in_ready[i] + in_wait[i] <= 1U, "task linked twice");
        switch (tcb->state) {
        case RTOS_STATE_READY:
            EXPECT(in_ready[i] == 1U, "READY task missing from its FIFO");
            break;
        case RTOS_STATE_RUNNING:
            EXPECT(tcb == g_rtos_tcb_current, "RUNNING task is not current");
            EXPECT(in_ready[i] + in_wait[i] == 0U, "RUNNING task is queued");
            break;
        case RTOS_STATE_WAITING:
            EXPECT(tcb->delay_ticks != 0U, "WAITING task has no timeout");
            if (tcb->wait_head != 0) {
                EXPECT(in_wait[i] == 1U,
                       "WAITING task missing from wait queue");
                break;
            }
            /* Event waiter: on no queue, and no set left a match pending. */
            EXPECT(in_ready[i] + in_wait[i] == 0U, "event waiter is queued");
            EXPECT(tcb->wait_arg != 0U, "event waiter has no mask");
            EXPECT((tcb->event_bits & tcb->wait_arg) == 0U,
                   "event waiter sleeps on a pending match");
            break;
        case RTOS_STATE_DELAYED:
            EXPECT(in_ready[i] + in_wait[i] == 0U, "DELAYED task is queued");
            EXPECT(tcb->delay_ticks != 0U, "DELAYED task has no ticks left");
            break;
        default:
            fail("task in INACTIVE or unknown state");
        }
    }
    EXPECT(s_idle_tcb.state == RTOS_STATE_READY ||
               s_idle_tcb.state == RTOS_STATE_RUNNING,
           "idle left READY / RUNNING");
}

/* rtos_task_info lists all_tasks in order and agrees with each TCB. */
static void check_task_info(void)
{
    rtos_task_info_t info;

    EXPECT(rtos_task_count() == task_count, "task count mismatch");
    for (uint32_t i = 0U; i < task_count; i++) {
        const rtos_tcb_t *tcb = all_tasks[i];

        EXPECT(rtos_task_info(i, &info), "listed task has no info");
        EXPECT(info.tcb == tcb, "info out of table order");
        EXPECT(info.state == (rtos_task_state_t)tcb->state,
               "info state mismatch");
        EXPECT((info.wait_list != 0) ==
                   (tcb->state == RTOS_STATE_WAITING && tcb->wait_head != 0),
               "wait list outside an object wait");
        EXPECT(info.stack_unused <= info.stack_bytes - 4U,
               "stack margin exceeds the usable stack");
    }
    EXPECT(!rtos_task_info(task_count, &info), "info past the last task");
}

/* run_prio is the base prio, raised to the most urgent held ceiling. */
static void check_priorities(void)
{
    for (uint32_t i = 0U; i < task_count; i++) {
        const rtos_tcb_t *tcb = all_tasks[i];
        uint8_t expected      = tcb->prio;

        for (const rtos_mutex_t *m = tcb->held; m != 0; m = m->held_next) {
            EXPECT(m->owner == tcb, "held mutex owned by another task");
            if (m->ceiling < expected) {
                expected = m->ceiling;
            }
        }
        EXPECT(tcb->run_prio == expected, "run_prio does not match ceilings");
    }
}

/* With no switch pending, current is RUNNING and nothing ready beats it. */
static void check_scheduling(void)
{
    if (s_switch_pending != 0U) {
        return;
    }
    EXPECT(g_rtos_tcb_current != 0 &&
               g_rtos_tcb_current->state == RTOS_STATE_RUNNING,
           "no switch pending but current is not RUNNING");
    EXPECT(s_ready_bitmap == 0U ||
               ready_prio_most_urgent() >= g_rtos_tcb_current->run_prio,
           "a more urgent task is ready but no switch is pending");
}

/* Check every kernel invariant after an event. */
static void check_invariants(void)
{
    uint32_t in_ready[MAX_TASKS] = { 0 };
    uint32_t in_wait[MAX_TASKS]  = { 0 };

    check_ready_fifos(in_ready);
    check_wait_queues(in_wait);
    check_task_states(in_ready, in_wait);
    check_task_info();
    check_priorities();
    check_scheduling();
}

/*
 * ------------------------------------------------------------------------
 * Events
 * ----------------------------------------------------------------------
 */

static void run_event(enum event ev)
{
    cur_event = event_names[ev];
    event_runs[ev]++;
}

/* Event: PendSV picks the next task. */
static void event_pendsv(void)
{
    run_event(EV_PENDSV);
    host_in_isr      = 14U;
    s_switch_pending = 0U;
    (void)rtos_sched_next();
    host_in_isr = 0U;
}

/* Event: one SysTick. */
static void event_systick(void)
{
    run_event(EV_SYSTICK);
    host_in_isr = 15U;
    rtos_sched_tick();
    host_in_isr = 0U;
}

/* Event: an ISR gives a random semaphore. */
static void event_isr_give(void)
{
    run_event(EV_ISR_GIVE);
    host_in_isr = 16U;
    rtos_sem_give(&sems[rnd(SEM_COUNT)]);
    host_in_isr = 0U;
}

/* Event: an ISR tries to send to a random queue. */
static void event_isr_queue_send(void)
{
    run_event(EV_ISR_QUEUE_SEND);
    host_in_isr = 18U;
    (void)rtos_queue_send(&queues[rnd(QUEUE_COUNT)], rnd(1000U), 0U);
    host_in_isr = 0U;
}

/* A random user task (all_tasks ends with idle). */
static rtos_tcb_t *pick_user_task(void)
{
    return all_tasks[rnd(task_count - 1U)];
}

/* A random nonzero set of four event bits. */
static uint32_t pick_event_bits(void)
{
    return 1U + rnd(15U);
}

/* Event: an ISR sets random event bits on a random user task. */
static void event_isr_event_set(void)
{
    run_event(EV_ISR_EVENT_SET);
    host_in_isr = 17U;
    rtos_event_set(pick_user_task(), pick_event_bits());
    host_in_isr = 0U;
}

/* A random mutex the current task may legally lock, or 0 if none. */
static rtos_mutex_t *pick_lockable_mutex(void)
{
    rtos_mutex_t *m = &mutexes[rnd(MUTEX_COUNT)];

    /*
     * Not too urgent for the ceiling, and not a recursive lock. Locking one
     * another task owns would panic; ceilings must make that impossible.
     */
    if (g_rtos_tcb_current->prio < m->ceiling ||
        m->owner == g_rtos_tcb_current) {
        return 0;
    }
    return m;
}

/*
 * A legal call from the running user task. Holding a mutex rules out any
 * call that could block.
 */
static void event_task_call(void)
{
    const uint8_t holds_mutex = g_rtos_tcb_current->held != 0;
    rtos_mutex_t *m;
    uint32_t timeout = 0U; /* try-once is legal while holding */

    if (holds_mutex == 0U) {
        timeout = (rnd(4) == 0U) ? RTOS_WAIT_FOREVER : rnd(5);
    }

    switch (rnd(10)) {
    case 0:
        if (holds_mutex == 0U) {
            run_event(EV_DELAY);
            rtos_delay(rnd(4)); /* 0 is a yield */
        }
        break;
    case 1:
        if (holds_mutex == 0U) {
            run_event(EV_YIELD);
            rtos_yield();
        }
        break;
    case 2:
        run_event(EV_SEM_TAKE);
        (void)rtos_sem_take(&sems[rnd(SEM_COUNT)], timeout);
        break;
    case 3:
        run_event(EV_SEM_GIVE);
        rtos_sem_give(&sems[rnd(SEM_COUNT)]);
        break;
    case 4:
        run_event(EV_EVENT_WAIT);
        (void)rtos_event_wait(pick_event_bits(), timeout);
        break;
    case 5:
        run_event(EV_EVENT_SET);
        rtos_event_set(pick_user_task(), pick_event_bits());
        break;
    case 6:
        m = pick_lockable_mutex();
        if (m != 0) {
            run_event(EV_MUTEX_LOCK);
            rtos_mutex_lock(m);
        }
        break;
    case 7:
        run_event(EV_QUEUE_SEND);
        (void)rtos_queue_send(&queues[rnd(QUEUE_COUNT)], rnd(1000U), timeout);
        break;
    case 8: {
        uint32_t item;

        run_event(EV_QUEUE_RECV);
        (void)rtos_queue_recv(&queues[rnd(QUEUE_COUNT)], &item, timeout);
        break;
    }
    default:
        if (holds_mutex != 0U) {
            run_event(EV_MUTEX_UNLOCK); /* LIFO: the latest lock */
            rtos_mutex_unlock(g_rtos_tcb_current->held);
        }
        break;
    }
}

/*
 * Pick the next event. Thread code runs only with no PendSV pending: on the
 * target a pended PendSV is taken as soon as the task leaves its crit, but
 * SysTick and device IRQs can still run first.
 */
static void play_one_event(void)
{
    const uint32_t roll = rnd(100U);

    if (s_switch_pending != 0U && roll < 45U) {
        event_pendsv();
    } else if (roll < 60U) {
        event_systick();
    } else if (roll < 64U) {
        event_isr_give();
    } else if (roll < 68U) {
        event_isr_event_set();
    } else if (roll < 72U) {
        event_isr_queue_send();
    } else if (s_switch_pending == 0U && g_rtos_tcb_current != &s_idle_tcb) {
        event_task_call();
    }
    /* Otherwise idle sleeps, or the task waits for the pending PendSV. */
}

/*
 * ------------------------------------------------------------------------
 * Scenario setup
 * ----------------------------------------------------------------------
 */

static void reset_kernel(void)
{
    g_rtos_tcb_current = 0;
    s_ready_bitmap     = 0U;
    s_tasks            = 0;
    s_task_count       = 0U;
    memset(s_ready_fifo_tail, 0, sizeof(s_ready_fifo_tail));
    memset(&s_idle_tcb, 0, sizeof(s_idle_tcb));
    memset(user_tcbs, 0, sizeof(user_tcbs));
    s_switch_pending = 0U;
    host_in_isr      = 0U;
    rtos_host_crit_reset();
}

/* Random task set, semaphores and mutexes, then the real rtos_start. */
static void setup_scenario(uint32_t seed)
{
    const uint32_t user_count = 1U + rnd(MAX_USER_TASKS);

    cur_seed  = seed;
    cur_step  = 0U;
    cur_event = 0;
    reset_kernel();

    for (uint32_t i = 0U; i < user_count; i++) {
        task_table[i] = (rtos_task_config_t) {
            .tcb         = &user_tcbs[i],
            .fn          = dummy_fn,
            .stack       = user_stacks[i],
            .stack_bytes = sizeof(user_stacks[i]),
            .prio        = (uint8_t)rnd(RTOS_PRIO_USER_LOWEST + 1U),
        };
        all_tasks[i] = &user_tcbs[i];
    }
    all_tasks[user_count] = &s_idle_tcb;
    task_count            = user_count + 1U;

    for (uint32_t s = 0U; s < SEM_COUNT; s++) {
        rtos_sem_init(&sems[s], rnd(3U));
    }
    for (uint32_t m = 0U; m < MUTEX_COUNT; m++) {
        rtos_mutex_init(&mutexes[m], (uint8_t)rnd(RTOS_PRIO_USER_LOWEST + 1U));
    }
    for (uint32_t q = 0U; q < QUEUE_COUNT; q++) {
        rtos_queue_init(&queues[q], queue_bufs[q],
                        (uint8_t)(1U + rnd(QUEUE_DEPTH)));
    }

    rtos_init(task_table, user_count);
    if (setjmp(start_jmp) == 0) {
        rtos_start();
    }
    /* rtos_port_start unmasks IRQs; the host crit models that. */
    rtos_host_crit_reset();
}

/*
 * ------------------------------------------------------------------------
 * Tests
 * ----------------------------------------------------------------------
 */

void setUp(void) {}

void tearDown(void) {}

void test_random_interleavings_keep_scheduler_invariants(void)
{
    memset(event_runs, 0, sizeof(event_runs));

    for (uint32_t seed = 1U; seed <= FUZZ_SCENARIOS; seed++) {
        rng_state = seed * 2654435761U; /* spread nearby seeds apart */
        setup_scenario(seed);
        for (cur_step = 0U; cur_step < FUZZ_STEPS; cur_step++) {
            play_one_event();
            check_invariants();
        }
    }

    /* Guard against a run that silently skipped an event type. */
    for (uint32_t ev = 0U; ev < EV_COUNT; ev++) {
        TEST_ASSERT_GREATER_THAN_UINT32_MESSAGE(0U, (uint32_t)event_runs[ev],
                                                event_names[ev]);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_random_interleavings_keep_scheduler_invariants);
    return UNITY_END();
}
