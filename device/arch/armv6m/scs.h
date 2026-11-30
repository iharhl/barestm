#ifndef SCS_H
#define SCS_H

/**
 * @file
 * @brief ARMv6-M System Control Space: SCB, NVIC and SysTick.
 *
 * Defined by Arm (not ST), so each Cortex-M family shares this map.
 */

#include <stdint.h>

/** @brief Exceptions 0-15 belong to the core; device IRQ0 is exception 16. */
#define STM32_CORE_VECTOR_COUNT 16U

/**
 * @name Private-peripheral bus addresses
 * @{
 */
#define SCB_BASE                0xE000E000U
#define NVIC_BASE               0xE000E100U
#define SYSTICK_BASE            0xE000E010U
/** @} */

/* ------------------------------------------------------------------ */
/*  NVIC - Nested Vectored Interrupt Controller                       */
/* ------------------------------------------------------------------ */
/**
 * @name NVIC registers
 * ARMv6-M has at most 32 IRQs: 1 word per function (ISER/ICER/ISPR/ICPR,
 * covering lines 0-31 in a single 32-bit register) and 8 IPR registers.
 * @{
 */
#define NVIC_ISER               ((volatile uint32_t *)(NVIC_BASE + 0x000))
#define NVIC_ICER               ((volatile uint32_t *)(NVIC_BASE + 0x080))
#define NVIC_ISPR               ((volatile uint32_t *)(NVIC_BASE + 0x100))
#define NVIC_ICPR               ((volatile uint32_t *)(NVIC_BASE + 0x180))
/** @} */

#define NVIC_ALL_IRQS_MASK      0xFFFFFFFFU
#define NVIC_IRQS_PER_WORD      32U

/* ------------------------------------------------------------------ */
/*  SCB - System Control Block                                        */
/* ------------------------------------------------------------------ */
#define SCB_VTOR                (*(volatile uint32_t *)(SCB_BASE + 0xD08))
#define SCB_ICSR                (*(volatile uint32_t *)(SCB_BASE + 0xD04))
#define SCB_AIRCR               (*(volatile uint32_t *)(SCB_BASE + 0xD0C))
#define SCB_SHPR2               (*(volatile uint32_t *)(SCB_BASE + 0xD1C))
#define SCB_SHPR3               (*(volatile uint32_t *)(SCB_BASE + 0xD20))

#define SCB_ICSR_PENDSTCLR      (1U << 25) /**< Clear SysTick pending */
#define SCB_ICSR_PENDSVCLR      (1U << 27) /**< Clear PendSV pending  */
#define SCB_ICSR_PENDSVSET      (1U << 28) /**< Set PendSV pending    */

#define SCB_AIRCR_VECTKEY       (0x05FAU << 16)
#define SCB_AIRCR_SYSRESETREQ   (1U << 2)

/* ------------------------------------------------------------------ */
/*  SysTick - 24-bit system tick timer                                */
/* ------------------------------------------------------------------ */
#define STK_RVR_MAX             0x00FFFFFFU
#define STK_CSR                 (*(volatile uint32_t *)(SYSTICK_BASE + 0x00))
#define STK_RVR                 (*(volatile uint32_t *)(SYSTICK_BASE + 0x04))
#define STK_CVR                 (*(volatile uint32_t *)(SYSTICK_BASE + 0x08))

#define STK_CSR_ENABLE          (1U << 0)
#define STK_CSR_TICKINT         (1U << 1) /**< Interrupt on wraparound */
#define STK_CSR_CLKSOURCE       (1U << 2) /**< 0 = external, 1 = core  */
#define STK_CSR_COUNTFLAG       (1U << 16)

#endif /* SCS_H */
