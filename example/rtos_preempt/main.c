/*
 * Example: preemptive kernel with two tasks, an ISR semaphore, and a
 * ceiling mutex. Links barestm::firmware_direct + barestm::rtos_preempt.
 */

#include "device.h"
#include "rtos_mutex.h"
#include "rtos_sem.h"
#include "rtos_task.h"

#define EXTI0_1_IRQn 5U

static rtos_tcb_t hard_tcb;
static rtos_tcb_t bg_tcb;
static uint32_t hard_stack[96] __attribute__((aligned(8)));
static uint32_t bg_stack[96] __attribute__((aligned(8)));

static rtos_sem_t irq_sem;
static rtos_mutex_t shared_mutex;

__attribute__((section(".noinit"))) static uint32_t hard_count;
__attribute__((section(".noinit"))) static uint32_t bg_count;

void isr_exti0_1(void)
{
    rtos_sem_give_from_isr(&irq_sem);
}

static void hard_task(void *arg)
{
    (void)arg;
    for (;;) {
        (void)rtos_sem_take(&irq_sem, RTOS_WAIT_FOREVER);
        rtos_mutex_lock(&shared_mutex);
        hard_count++;
        rtos_mutex_unlock(&shared_mutex);
    }
}

static void bg_task(void *arg)
{
    (void)arg;
    for (;;) {
        rtos_mutex_lock(&shared_mutex);
        bg_count++;
        rtos_mutex_unlock(&shared_mutex);
        NVIC_ISPR[0] = (1U << EXTI0_1_IRQn);
        rtos_delay(5U);
    }
}

int main(void)
{
    rtos_sem_init(&irq_sem, 0U);
    rtos_mutex_init(&shared_mutex, 0U);

    rtos_task_create(&hard_tcb, hard_task, 0, hard_stack, sizeof(hard_stack),
                     0U, 0U);
    rtos_task_create(&bg_tcb, bg_task, 0, bg_stack, sizeof(bg_stack), 5U, 0U);

    NVIC_ISER[0] = (1U << EXTI0_1_IRQn);
    rtos_start();
}
