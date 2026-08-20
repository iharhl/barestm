#include "rtos_port.h"

#include "device.h"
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

#if RTOS_SYSTICK_RELOAD > 0x00FFFFFFU
#error "SysTick reload does not fit in 24 bits"
#endif

#define RTOS_EXC_PRIO_PENDSV  0xC0U /* least urgent: runs the switch */
#define RTOS_EXC_PRIO_SYSTICK 0x80U /* above PendSV; tick only pends it */
#define RTOS_XPSR_THUMB       0x01000000U

extern uint32_t _estack;

/* First PSP frame so PendSV can "return" into fn as if from an exception. */
void rtos_port_stack_init(rtos_tcb_t *tcb,
                          void (*fn)(void *),
                          // cppcheck-suppress constParameterPointer
                          void *arg,
                          void *stack,
                          uint32_t stack_bytes)
{
    uint32_t *top;
    uint32_t i;

    top = (uint32_t *)(void *)((uint8_t *)stack + stack_bytes);

    top--;
    *top = RTOS_XPSR_THUMB; /* xPSR: Thumb bit required on M0+ */
    top--;
    *top = (uint32_t)fn | 1U; /* PC */
    top--;
    *top = (uint32_t)rtos_task_exit | 1U; /* LR: returning from fn halts */
    top--;
    *top = 0U; /* r12 */
    top--;
    *top = 0U; /* r3 */
    top--;
    *top = 0U; /* r2 */
    top--;
    *top = 0U; /* r1 */
    top--;
    *top = (uint32_t)arg; /* r0 */

    for (i = 0U; i < 8U; i++) {
        top--;
        *top = 0U; /* r4-r11 */
    }

    tcb->sp = top;
}

void rtos_port_pend_switch(void)
{
    SCB_ICSR = SCB_ICSR_PENDSVSET; /* request; switch runs in PendSV */
}

void rtos_port_idle(void)
{
    __asm__ volatile("wfi" ::: "memory");
}

uint32_t rtos_port_in_isr(void)
{
    uint32_t ipsr;

    /* Non-zero IPSR means handler mode. give_from_isr uses this. */
    __asm__ volatile("mrs %0, ipsr" : "=r"(ipsr));
    return ipsr;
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
    SYST_CSR = 0U;
    SYST_RVR = RTOS_SYSTICK_RELOAD;
    SYST_CVR = 0U;
    SYST_CSR = SYST_CSR_ENABLE | SYST_CSR_TICKINT | SYST_CSR_CLKSOURCE;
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
    __asm__ volatile("cpsie i" ::: "memory");
    for (;;) {
        __asm__ volatile("wfi");
    }
}

void isr_systick(void)
{
    rtos_sched_tick();
}

/*
 * Mask IRQs for the whole switch: SysTick and device IRQs are higher
 * priority than PendSV and would otherwise mutate the ready queues
 * inside rtos_sched_next. Cortex-M0+ has no BASEPRI.
 *
 * Save r4-r11 on the outgoing PSP, rebase MSP to _estack so the first
 * return through PSP does not leave reset/main frames on the handler
 * stack, pick the next TCB, restore, return with EXC_RETURN 0xFFFFFFFD
 * (thread mode, PSP).
 */
__attribute__((naked)) void isr_pendsv(void)
{
    __asm__ volatile(".syntax unified            \n"
                     "cpsid i                   \n"
                     "ldr   r1, =g_rtos_current \n"
                     "ldr   r2, [r1]            \n"
                     "cmp   r2, #0              \n"
                     "beq   1f                  \n"
                     "mrs   r0, psp             \n"
                     "movs  r3, #32             \n"
                     "subs  r0, r0, r3          \n"
                     "str   r0, [r2]            \n"
                     "stmia r0!, {r4-r7}        \n"
                     "mov   r4, r8              \n"
                     "mov   r5, r9              \n"
                     "mov   r6, r10             \n"
                     "mov   r7, r11             \n"
                     "stmia r0!, {r4-r7}        \n"
                     "1:                        \n"
                     "ldr   r3, =_estack        \n"
                     "msr   msp, r3             \n"
                     "bl    rtos_sched_next     \n"
                     "ldr   r0, [r0]            \n"
                     "movs  r3, #16             \n"
                     "adds  r0, r0, r3          \n"
                     "ldmia r0!, {r4-r7}        \n"
                     "mov   r8, r4              \n"
                     "mov   r9, r5              \n"
                     "mov   r10, r6             \n"
                     "mov   r11, r7             \n"
                     "movs  r3, #32             \n"
                     "subs  r0, r0, r3          \n"
                     "ldmia r0!, {r4-r7}        \n"
                     "movs  r3, #16             \n"
                     "adds  r0, r0, r3          \n"
                     "msr   psp, r0             \n"
                     "cpsie i                   \n"
                     "ldr   r0, =0xFFFFFFFD     \n"
                     "mov   lr, r0              \n"
                     "bx    lr                  \n");
}
