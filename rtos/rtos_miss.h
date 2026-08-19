#ifndef RTOS_MISS_H
#define RTOS_MISS_H

/*
 * Deadline-miss hook. Called from SysTick (ISR context, IRQs unmasked).
 * Must not block. Weak default writes CRASH_FAULT_DEADLINE and halts.
 * Override by defining a strong rtos_on_deadline_miss.
 */

struct rtos_tcb;

void rtos_on_deadline_miss(struct rtos_tcb *tcb);

#endif /* RTOS_MISS_H */
