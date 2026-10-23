#include "rtos_port.h"

#include "cpu.h"
#include "device.h"
#include "interrupts.h"
#include "rtos_internal.h"

#ifndef RTOS_TICK_HZ
#define RTOS_TICK_HZ 1000U
#endif

#if (RTOS_TICK_HZ) == 0U
#error "RTOS_TICK_HZ must be positive"
#endif

#define RTOS_SYSTICK_RELOAD ((SYSTEM_CORE_CLOCK_HZ / (RTOS_TICK_HZ)) - 1U)

#if (SYSTEM_CORE_CLOCK_HZ / (RTOS_TICK_HZ)) < 2U
#error "RTOS_TICK_HZ is too high for SYSTEM_CORE_CLOCK_HZ"
#endif

#if RTOS_SYSTICK_RELOAD > STK_RVR_MAX
#error "SysTick reload does not fit in 24 bits"
#endif

#define RTOS_EXC_PRIO_PENDSV  0xC0U /* least urgent: runs the switch */
#define RTOS_EXC_PRIO_SYSTICK 0x80U /* above PendSV; tick only pends it */
#define RTOS_XPSR_THUMB       0x01000000U
#define RTOS_PORT_FRAME_WORDS 16U

/* First PSP frame so PendSV can "return" into fn as if from an exception. */
// cppcheck-suppress-begin funcArgNamesDifferentUnnamed
void rtos_port_stack_init(rtos_tcb_t *tcb,
                          void (*fn)(void *),
                          // cppcheck-suppress constParameterPointer
                          void *arg,
                          void *stack,
                          uint32_t stack_bytes)
{
    /* PSP: r4-r11 at [0..7], then r0 r1 r2 r3 r12 LR PC xPSR. */
    uint32_t *top = (uint32_t *)(void *)((uint8_t *)stack + stack_bytes);
    top -= RTOS_PORT_FRAME_WORDS;
    for (uint32_t i = 0U; i < RTOS_PORT_FRAME_WORDS; i++) {
        top[i] = 0U;
    }
    top[8]  = (uint32_t)arg;                 /* r0 */
    top[13] = (uint32_t)rtos_task_exit | 1U; /* LR: returning from fn halts */
    top[14] = (uint32_t)fn | 1U;             /* PC */
    top[15] = RTOS_XPSR_THUMB; /* xPSR: Thumb bit required on M0+ */
    tcb->sp = top;
}
// cppcheck-suppress-end funcArgNamesDifferentUnnamed

void rtos_port_pend_switch(void)
{
    SCB_ICSR = SCB_ICSR_PENDSVSET; /* request; switch runs in PendSV */
}

void rtos_port_idle(void)
{
    cpu_wfi();
}

uint32_t rtos_port_in_isr(void)
{
    /* Non-zero IPSR means handler mode. give_from_isr uses this. */
    return cpu_get_ipsr();
}

static void exception_priority_init(void)
{
    /*
     * If the switch ran inside SysTick, a device IRQ could preempt it
     * and mutate the ready queues mid-move. Tick only pends PendSV.
     */
    SCB_SHPR3 = (RTOS_EXC_PRIO_SYSTICK << 24) | (RTOS_EXC_PRIO_PENDSV << 16);
}

static void systick_init(void)
{
    STK_CSR = 0U;
    STK_RVR = RTOS_SYSTICK_RELOAD;
    STK_CVR = 0U;
    STK_CSR = STK_CSR_ENABLE | STK_CSR_TICKINT | STK_CSR_CLKSOURCE;
}

void rtos_port_start(void)
{
    exception_priority_init();
    systick_init();
    rtos_port_pend_switch();
    /*
     * rtos_start() entered a crit and never exits. Arm the tick and first
     * PendSV first, then unmask so that PendSV can run.
     */
    irq_enable();
    for (;;) {
        cpu_wfi();
    }
}

void isr_systick(void)
{
    rtos_sched_tick();
}
