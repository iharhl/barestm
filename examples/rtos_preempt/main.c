/*
 * Example: preemptive kernel with two tasks, an ISR semaphore, a ceiling
 * mutex, and a queue. Links barestm::firmware_direct + barestm::rtos_preempt.
 */

#include "cpu.h"
#include "crash_dump.h"
#include "device.h"
#include "interrupts.h"
#include "rtos.h"

#define HARD_WDG_TICKS 20U
#define COUNT_DEPTH    4U

static rtos_tcb_t hard_tcb;
static rtos_tcb_t bg_tcb;
static uint32_t hard_stack[96] ATTR_ALIGNED(8);
static uint32_t bg_stack[96] ATTR_ALIGNED(8);

static rtos_sem_t irq_sem;
static rtos_mutex_t shared_mutex;
static rtos_queue_t count_queue;
static uint32_t count_buf[COUNT_DEPTH];

static volatile uint32_t hard_count;
static volatile uint32_t bg_count;
static volatile uint32_t shared_count;
static volatile uint32_t irq_count;
static volatile uint32_t last_hard_count;

/*
 * Replaces the weak default called when a task watchdog expires.
 *  Default just does crash dump capture and halts.
 */
void rtos_wdg_expired_cb(const rtos_tcb_t *tcb)
{
    /* do something... */

    crash_dump_capture(CRASH_FAULT_RTOS_WDG, (uint32_t)(uintptr_t)tcb);
}

void isr_exti0_1(void)
{
    irq_count++;
    rtos_sem_give(&irq_sem);
}

/*
 * Urgent task: on each EXTI give, bump the shared counter and report to
 * bg_task.
 */
static void hard_task(void *arg)
{
    (void)arg;
    for (;;) {
        (void)rtos_sem_take(&irq_sem, RTOS_WAIT_FOREVER);
        rtos_mutex_lock(&shared_mutex);
        shared_count++;
        hard_count++;
        rtos_mutex_unlock(&shared_mutex);
        /* Report to bg task. */
        (void)rtos_queue_send(&count_queue, hard_count, 0U);
        rtos_wdg_feed();
    }
}

/*
 * Background task: trigger EXTI while holding the mutex, then drain the counts
 * hard_task reports.
 */
static void bg_task(void *arg)
{
    (void)arg;
    for (;;) {
        rtos_mutex_lock(&shared_mutex);
        shared_count++;
        bg_count++;
        /*
         * Wake the hard task while bg task priority is raised to the ceiling.
         * It can take the mutex only after we release it. ISB makes the
         * pending interrupt reach the CPU before the unlock.
         */
        NVIC_ISPR[0] = (1U << EXTI0_1_IRQn);
        cpu_dsb();
        cpu_isb();
        rtos_mutex_unlock(&shared_mutex);
        rtos_delay(5U);
        uint32_t count;
        while (rtos_queue_recv(&count_queue, &count, 0U)) {
            last_hard_count = count;
        }
    }
}

static const rtos_task_config_t tasks[] = {
    {
        .tcb         = &hard_tcb,
        .fn          = hard_task,
        .stack       = hard_stack,
        .stack_bytes = sizeof(hard_stack),
        .prio        = 0U,
    },
    {
        .tcb         = &bg_tcb,
        .fn          = bg_task,
        .stack       = bg_stack,
        .stack_bytes = sizeof(bg_stack),
        .prio        = 5U,
    },
};

int main(void)
{
    rtos_sem_init(&irq_sem, 0U);
    rtos_mutex_init(&shared_mutex, 0U);
    rtos_queue_init(&count_queue, count_buf, COUNT_DEPTH);

    rtos_init(tasks, sizeof(tasks) / sizeof(tasks[0]));
    rtos_wdg_start(&hard_tcb, HARD_WDG_TICKS);

    nvic_enable_irq(EXTI0_1_IRQn);
    rtos_start();
}
