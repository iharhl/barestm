#ifndef RTOS_PORT_H
#define RTOS_PORT_H

/*
 * CPU port: context switch, SysTick, idle WFI.
 * The linked .c is chosen from STM32_CPU.
 */

#include <stdint.h>

#include "rtos_task.h"

/*
 * Build a fake exception frame at the stack top and point tcb->sp at it.
 * The first PendSV into tcb pops it and starts fn(arg).
 */
void rtos_port_stack_init(rtos_tcb_t *tcb,
                          void (*fn)(void *),
                          void *arg,
                          void *stack,
                          uint32_t stack_bytes);

/* Request a context switch. It runs in PendSV once IRQs are unmasked. */
void rtos_port_pend_switch(void);

/* Arm SysTick and the first PendSV, then unmask IRQs. Never returns. */
void rtos_port_start(void) ATTR_NORETURN;

/* Sleep until the next interrupt. */
void rtos_port_idle(void);

/* Return 0 if in thread mode (no active exception/interrupt). */
uint32_t rtos_port_in_isr(void);

#endif /* RTOS_PORT_H */
