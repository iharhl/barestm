#ifndef RTOS_PORT_H
#define RTOS_PORT_H

/*
 * CPU port: context switch, SysTick, idle WFI. Host tests stub it.
 * The linked .c is chosen from STM32_CPU.
 */

#include <stdint.h>

#include "rtos_task.h"

void rtos_port_stack_init(rtos_tcb_t *tcb,
                          void (*fn)(void *),
                          void *arg,
                          void *stack,
                          uint32_t stack_bytes);
void rtos_port_pend_switch(void);
void rtos_port_start(void) __attribute__((__noreturn__));
void rtos_port_idle(void);
uint32_t rtos_port_in_isr(void);

/* Initial PSP LR. Returning from the task function lands here and halts. */
void rtos_task_exit(void);

#endif /* RTOS_PORT_H */
