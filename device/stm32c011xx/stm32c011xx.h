#ifndef STM32C011XX_H
#define STM32C011XX_H

/*
 * Minimal register map for STM32C011xx (Cortex-M0+).
 * Only the registers needed by the current startup and low-layer
 * drivers are defined.
 */

#include <stdint.h>

#include "cpu.h"

/* ------------------------------------------------------------------ */
/*  Peripheral base addresses                                         */
/* ------------------------------------------------------------------ */
#define PERIPH_BASE    0x40000000U
#define RCC_BASE       (PERIPH_BASE + 0x00021000U)
#define FLASH_REG_BASE (PERIPH_BASE + 0x00022000U)
#define CRC_BASE       (PERIPH_BASE + 0x00023000U)
#define USART1_BASE    (PERIPH_BASE + 0x00013800U)
#define IWDG_BASE      (PERIPH_BASE + 0x00003000U)
#define WWDG_BASE      (PERIPH_BASE + 0x00002C00U)
#define DBG_BASE       (PERIPH_BASE + 0x00015800U)

/* I/O port registers live on the separate IOPORT bus. */
#define GPIOA_BASE     0x50000000U

/* Private-peripheral bus (SCB, NVIC, SysTick). */
#define SCB_BASE       0xE000E000U
#define NVIC_BASE      0xE000E100U
#define SYSTICK_BASE   0xE000E010U

/* ------------------------------------------------------------------ */
/*  RCC - Reset & Clock Control                                       */
/* ------------------------------------------------------------------ */
/*
 * After reset the HSI48 oscillator is selected as HSISYS. The reset value
 * of HSIDIV is /4, so the core starts at 12 MHz. This project does not
 * change the clock source during bootloader startup. CMake
 * SYSTEM_CORE_CLOCK_HZ is the source of truth; this fallback is for
 * host tests that include the map without the package compile definition.
 */
#ifndef SYSTEM_CORE_CLOCK_HZ
#define SYSTEM_CORE_CLOCK_HZ 12000000U
#endif

#define RCC_CR_OFFSET      0x00U
#define RCC_IOPENR_OFFSET  0x34U
#define RCC_AHBENR_OFFSET  0x38U
#define RCC_APBENR1_OFFSET 0x3CU
#define RCC_APBENR2_OFFSET 0x40U
#define RCC_CSR2_OFFSET    0x60U

#define RCC_CR             (*(volatile uint32_t *)(RCC_BASE + RCC_CR_OFFSET))
#define RCC_IOPENR       (*(volatile uint32_t *)(RCC_BASE + RCC_IOPENR_OFFSET))
#define RCC_AHBENR       (*(volatile uint32_t *)(RCC_BASE + RCC_AHBENR_OFFSET))
#define RCC_APBENR1      (*(volatile uint32_t *)(RCC_BASE + RCC_APBENR1_OFFSET))
#define RCC_APBENR2      (*(volatile uint32_t *)(RCC_BASE + RCC_APBENR2_OFFSET))
#define RCC_CSR2         (*(volatile uint32_t *)(RCC_BASE + RCC_CSR2_OFFSET))

/* RCC_CR bit definitions. */
#define RCC_CR_HSION     (1U << 8)
#define RCC_CR_HSIRDY    (1U << 10)

/* RCC_AHBENR - AHB peripheral clock enable. */
/* The CRC peripheral is on AHB; CRCEN is bit 12. */
#define RCC_AHBENR_CRCEN (1U << 12)

/* RCC_IOPENR - I/O port clock enable. */
#define RCC_IOPENR_GPIOAEN   (1U << 0)

/* RCC_APBENR2 - APB peripheral clock enable (USART1 is on APB2). */
#define RCC_APBENR2_USART1EN (1U << 14)

#define RCC_APBENR1_WWDGEN   (1U << 11)
#define RCC_APBENR1_DBGEN    (1U << 27)

#define RCC_CSR2_RMVF        (1U << 23)
#define RCC_CSR2_OBLRSTF     (1U << 25)
#define RCC_CSR2_PINRSTF     (1U << 26)
#define RCC_CSR2_PWRRSTF     (1U << 27)
#define RCC_CSR2_SFTRSTF     (1U << 28)
#define RCC_CSR2_IWDGRSTF    (1U << 29)
#define RCC_CSR2_WWDGRSTF    (1U << 30)
#define RCC_CSR2_LPWRRSTF    (1U << 31)
#define RCC_CSR2_RESET_FLAGS (0x7FU << 25)

/*
 * Reset-cause interface for bootdata. Every device pack defines these
 * portable names as the registers behind them are device-specific:
 *   RESET_FLAGS_REG              register holding the reset flags
 *   RESET_FLAGS_RMVF             bit that clears all the flags
 *   RESET_CAUSE_FROM_FLAGS()     flags -> RESET_CAUSE_* bits
 */
#define RESET_FLAGS_REG      RCC_CSR2
#define RESET_FLAGS_RMVF     RCC_CSR2_RMVF

/*
 *   RCC_CSR2 flag   bit   RESET_CAUSE_*   bit   moved by
 *   OBLRSTF         25    OBL             7     its own test
 *   PINRSTF         26    PIN             2     its own test
 *   PWRRSTF         27    POR             0     its own test
 *   SFTRSTF         28    SW              3     one shared shift:
 *   IWDGRSTF        29    IWDG            4     (flags >> 25) & 0x78
 *   WWDGRSTF        30    WWDG            5     lands all four on
 *   LPWRRSTF        31    LPWR            6     bits 3-6
 *   (none)          -     BOR             1     never set
 *
 * C011 has no brownout flag: PWRRSTF covers power-on, power-down and
 * brownout, so a brownout reports as POR.
 */
#define RESET_CAUSE_FROM_FLAGS(flags)                              \
    ((((flags) >> 25) & 0x78U) |                                   \
     (((flags) & RCC_CSR2_PWRRSTF) != 0U ? RESET_CAUSE_POR : 0U) | \
     (((flags) & RCC_CSR2_PINRSTF) != 0U ? RESET_CAUSE_PIN : 0U) | \
     (((flags) & RCC_CSR2_OBLRSTF) != 0U ? RESET_CAUSE_OBL : 0U))

/* ------------------------------------------------------------------ */
/*  Watchdogs and debug freeze                                        */
/* ------------------------------------------------------------------ */
#define IWDG_KR                (*(volatile uint32_t *)(IWDG_BASE + 0x00U))
#define IWDG_PR                (*(volatile uint32_t *)(IWDG_BASE + 0x04U))
#define IWDG_RLR               (*(volatile uint32_t *)(IWDG_BASE + 0x08U))
#define IWDG_SR                (*(volatile uint32_t *)(IWDG_BASE + 0x0CU))
#define IWDG_WINR              (*(volatile uint32_t *)(IWDG_BASE + 0x10U))

#define IWDG_KR_START          0xCCCCU
#define IWDG_KR_UNLOCK         0x5555U
#define IWDG_KR_REFRESH        0xAAAAU
#define IWDG_SR_PVU            (1U << 0)
#define IWDG_SR_RVU            (1U << 1)
#define IWDG_SR_WVU            (1U << 2)
#define IWDG_SR_UPDATE_MASK    (IWDG_SR_PVU | IWDG_SR_RVU | IWDG_SR_WVU)

#define WWDG_CR                (*(volatile uint32_t *)(WWDG_BASE + 0x00U))
#define WWDG_CFR               (*(volatile uint32_t *)(WWDG_BASE + 0x04U))
#define WWDG_SR                (*(volatile uint32_t *)(WWDG_BASE + 0x08U))

#define WWDG_CR_WDGA           (1U << 7)
#define WWDG_CFR_WDGTB_POS     11U
#define WWDG_CFR_WDGTB_MASK    (7U << WWDG_CFR_WDGTB_POS)
#define WWDG_CFR_EWI           (1U << 9)
#define WWDG_SR_EWIF           (1U << 0)

#define DBG_APB_FZ1            (*(volatile uint32_t *)(DBG_BASE + 0x08U))
#define DBG_APB_FZ1_WWDG_STOP  (1U << 11)
#define DBG_APB_FZ1_IWDG_STOP  (1U << 12)

/* ------------------------------------------------------------------ */
/*  FLASH controller                                                  */
/* ------------------------------------------------------------------ */
#define FLASH_ACR              (*(volatile uint32_t *)(FLASH_REG_BASE + 0x00))
#define FLASH_KEYR             (*(volatile uint32_t *)(FLASH_REG_BASE + 0x08))
#define FLASH_SR               (*(volatile uint32_t *)(FLASH_REG_BASE + 0x10))
#define FLASH_CR               (*(volatile uint32_t *)(FLASH_REG_BASE + 0x14))

#define FLASH_ACR_LATENCY_MASK (7U << 0)
#define FLASH_ACR_LATENCY_0    (0U << 0)
#define FLASH_ACR_LATENCY_1    (1U << 0)
#define FLASH_ACR_PRFTEN       (1U << 3) /* Prefetch buffer enable */

#define FLASH_KEY1             0x45670123U
#define FLASH_KEY2             0xCDEF89ABU

#define FLASH_SR_EOP           (1U << 0)
#define FLASH_SR_OPERR         (1U << 1)
#define FLASH_SR_PROGERR       (1U << 3)
#define FLASH_SR_WRPERR        (1U << 4)
#define FLASH_SR_PGAERR        (1U << 5)
#define FLASH_SR_SIZERR        (1U << 6)
#define FLASH_SR_PGSERR        (1U << 7)
#define FLASH_SR_BSY1          (1U << 16)
#define FLASH_SR_CFGBSY        (1U << 18)

#define FLASH_CR_PG            (1U << 0)
#define FLASH_CR_PER           (1U << 1)
#define FLASH_CR_PNB_POS       3U
#define FLASH_CR_PNB           (0x7FU << FLASH_CR_PNB_POS)
#define FLASH_CR_STRT          (1U << 16)
#define FLASH_CR_LOCK          (1U << 31)

/* ------------------------------------------------------------------ */
/*  CRC calculation unit                                              */
/* ------------------------------------------------------------------ */
/*
 * The STM32C0 CRC unit implements polynomial division in GF(2) using
 * the default generator polynomial 0x04C11DB7 (CRC-32/MPEG2).  It
 * supports configurable polynomial size (7/8/16/32 bit), input bit
 * reversal, and output bit reversal via CRC_CR.
 *
 * IMPORTANT:
 *   The CRC peripheral processes bit 31 (MSB) of the written 32-bit
 *   value first. On a little-endian Cortex-M0+, reading 4 bytes from
 *   memory [b0,b1,b2,b3] as a uint32_t gives value b0|b1<<8|b2<<16|b3<<24
 *   which has b3 at the MSB. This means the CRC processes b3 first,
 *   then b2, then b1, then b0 - the REVERSE of their memory order.
 *
 *   To match a byte-by-byte CRC, the C driver (drivers/crc.c) and
 *   tools/crc.py MUST both use the SAME word-based algorithm.
 */

#define CRC_DR                 (*(volatile uint32_t *)(CRC_BASE + 0x00))
#define CRC_CR                 (*(volatile uint32_t *)(CRC_BASE + 0x08))
#define CRC_INIT               (*(volatile uint32_t *)(CRC_BASE + 0x10))

#define CRC_CR_RESET           (1U << 0)

/* ------------------------------------------------------------------ */
/*  GPIOA                                                             */
/* ------------------------------------------------------------------ */
/* STM32C011 GPIO registers use one two-bit mode field per pin. */
#define GPIOA_MODER_OFFSET     0x00U
#define GPIOA_OTYPER_OFFSET    0x04U
#define GPIOA_PUPDR_OFFSET     0x0CU
#define GPIOA_IDR_OFFSET       0x10U
#define GPIOA_ODR_OFFSET       0x14U
#define GPIOA_BSRR_OFFSET      0x18U
#define GPIOA_AFRL_OFFSET      0x20U
#define GPIOA_AFRH_OFFSET      0x24U

#define GPIOA_MODER  (*(volatile uint32_t *)(GPIOA_BASE + GPIOA_MODER_OFFSET))
#define GPIOA_OTYPER (*(volatile uint32_t *)(GPIOA_BASE + GPIOA_OTYPER_OFFSET))
#define GPIOA_PUPDR  (*(volatile uint32_t *)(GPIOA_BASE + GPIOA_PUPDR_OFFSET))
#define GPIOA_IDR    (*(volatile uint32_t *)(GPIOA_BASE + GPIOA_IDR_OFFSET))
#define GPIOA_ODR    (*(volatile uint32_t *)(GPIOA_BASE + GPIOA_ODR_OFFSET))
#define GPIOA_BSRR   (*(volatile uint32_t *)(GPIOA_BASE + GPIOA_BSRR_OFFSET))
#define GPIOA_AFRL   (*(volatile uint32_t *)(GPIOA_BASE + GPIOA_AFRL_OFFSET))
#define GPIOA_AFRH   (*(volatile uint32_t *)(GPIOA_BASE + GPIOA_AFRH_OFFSET))

#define GPIO_MODER_INPUT     0U
#define GPIO_MODER_OUTPUT    1U
#define GPIO_MODER_ALTERNATE 2U
#define GPIO_MODER_ANALOG    3U

#define GPIO_PUPDR_NONE      0U
#define GPIO_PUPDR_PULLUP    1U
#define GPIO_PUPDR_PULLDOWN  2U

/* PA0 / PA1 AF4 includes USART1. */
#define GPIOA_PA0_PIN        (1U << 0)
#define GPIOA_PA1_PIN        (1U << 1)
#define GPIOA_PA0_MODE_MASK  (3U << 0)
#define GPIOA_PA1_MODE_MASK  (3U << 2)
#define GPIOA_PA0_AFR_MASK   (0x0FU << 0)
#define GPIOA_PA1_AFR_MASK   (0x0FU << 4)
#define GPIOA_PA0_AF4        (4U << 0)
#define GPIOA_PA1_AF4        (4U << 4)

/* ------------------------------------------------------------------ */
/*  USART1                                                            */
/* ------------------------------------------------------------------ */
/* Register offsets follow the STM32C0 USART register map. */
#define USART_CR1_OFFSET     0x00U
#define USART_CR2_OFFSET     0x04U
#define USART_CR3_OFFSET     0x08U
#define USART_BRR_OFFSET     0x0CU
#define USART_ISR_OFFSET     0x1CU
#define USART_ICR_OFFSET     0x20U
#define USART_RDR_OFFSET     0x24U
#define USART_TDR_OFFSET     0x28U

#define USART1_CR1   (*(volatile uint32_t *)(USART1_BASE + USART_CR1_OFFSET))
#define USART1_CR2   (*(volatile uint32_t *)(USART1_BASE + USART_CR2_OFFSET))
#define USART1_CR3   (*(volatile uint32_t *)(USART1_BASE + USART_CR3_OFFSET))
#define USART1_BRR   (*(volatile uint32_t *)(USART1_BASE + USART_BRR_OFFSET))
#define USART1_ISR   (*(volatile uint32_t *)(USART1_BASE + USART_ISR_OFFSET))
#define USART1_ICR   (*(volatile uint32_t *)(USART1_BASE + USART_ICR_OFFSET))
#define USART1_RDR   (*(volatile uint32_t *)(USART1_BASE + USART_RDR_OFFSET))
#define USART1_TDR   (*(volatile uint32_t *)(USART1_BASE + USART_TDR_OFFSET))

/* USART_CR1 bits used by the polling driver. */
#define USART_CR1_UE (1U << 0)
#define USART_CR1_RE (1U << 2)
#define USART_CR1_TE (1U << 3)
#define USART_CR1_RXNEIE         (1U << 5)
#define USART_CR1_FIFOEN         (1U << 29)

/* USART_ISR status bits. */
#define USART_ISR_PE             (1U << 0)
#define USART_ISR_FE             (1U << 1)
#define USART_ISR_NE             (1U << 2)
#define USART_ISR_ORE            (1U << 3)
#define USART_ISR_RXNE           (1U << 5)
#define USART_ISR_TC             (1U << 6)
#define USART_ISR_TXE            (1U << 7)

/* USART_ICR write-one-to-clear bits. */
#define USART_ICR_PECF           (1U << 0)
#define USART_ICR_FECF           (1U << 1)
#define USART_ICR_NECF           (1U << 2)
#define USART_ICR_ORECF          (1U << 3)
#define USART_ICR_TCCF           (1U << 6)

/* ------------------------------------------------------------------ */
/*  EXTI                                                              */
/* ------------------------------------------------------------------ */
#define EXTI_BASE                (PERIPH_BASE + 0x00021800U)
#define EXTI_RTSR1               (*(volatile uint32_t *)(EXTI_BASE + 0x00U))
#define EXTI_FTSR1               (*(volatile uint32_t *)(EXTI_BASE + 0x04U))
#define EXTI_SWIER1              (*(volatile uint32_t *)(EXTI_BASE + 0x08U))
#define EXTI_RPR1                (*(volatile uint32_t *)(EXTI_BASE + 0x0CU))
#define EXTI_FPR1                (*(volatile uint32_t *)(EXTI_BASE + 0x10U))
#define EXTI_EXTICR1             (*(volatile uint32_t *)(EXTI_BASE + 0x60U))
#define EXTI_IMR1                (*(volatile uint32_t *)(EXTI_BASE + 0x80U))

/* ------------------------------------------------------------------ */
/*  NVIC - Nested Vectored Interrupt Controller                       */
/* ------------------------------------------------------------------ */
/* The M0+ has 1 word per function (ISER/ICER/ISPR/ICPR, covering all
   32 IRQ lines 0-31 in a single 32-bit register) and 8 IPR registers. */
#define NVIC_ISER                ((volatile uint32_t *)(NVIC_BASE + 0x000))
#define NVIC_ICER                ((volatile uint32_t *)(NVIC_BASE + 0x080))
#define NVIC_ISPR                ((volatile uint32_t *)(NVIC_BASE + 0x100))
#define NVIC_ICPR                ((volatile uint32_t *)(NVIC_BASE + 0x180))

#define NVIC_ALL_IRQS_MASK       0xFFFFFFFFU
#define NVIC_IRQS_PER_WORD       32U

/* Device IRQ numbers: bit index in NVIC_ISER/ICER/ISPR/ICPR.
 * Same order as IRQ0-IRQ31 in vectors.c. */
#define WWDG_IRQn                0U
#define RTC_IRQn                 2U
#define FLASH_IRQn               3U
#define RCC_IRQn                 4U
#define EXTI0_1_IRQn             5U
#define EXTI2_3_IRQn             6U
#define EXTI4_15_IRQn            7U
#define DMA1_CH1_IRQn            9U
#define DMA1_CH2_3_IRQn          10U
#define DMAMUX_IRQn              11U
#define ADC_IRQn                 12U
#define TIM1_BRK_UP_TRG_COM_IRQn 13U
#define TIM1_CC_IRQn             14U
#define TIM3_IRQn                16U
#define TIM14_IRQn               19U
#define TIM16_IRQn               21U
#define TIM17_IRQn               22U
#define I2C1_IRQn                23U
#define SPI1_IRQn                25U
#define USART1_IRQn              27U
#define USART2_IRQn              28U

/* Arm device IRQ so the NVIC can take it. */
static inline void nvic_enable_irq(uint32_t irqn)
{
    NVIC_ISER[0] = (1U << irqn);
}

/* Stop the NVIC taking this device IRQ. */
static inline void nvic_disable_irq(uint32_t irqn)
{
    NVIC_ICER[0] = (1U << irqn);
    /* DSB waits until the ICER write reaches the NVIC. ISB drops
     * already-fetched instructions that sampled the line as enabled,
     * so this IRQ cannot preempt after this method returns. */
    cpu_dsb();
    cpu_isb();
}

/* ------------------------------------------------------------------ */
/*  SCB - System Control Block                                        */
/* ------------------------------------------------------------------ */
#define SCB_VTOR              (*(volatile uint32_t *)(SCB_BASE + 0xD08))
#define SCB_ICSR              (*(volatile uint32_t *)(SCB_BASE + 0xD04))
#define SCB_AIRCR             (*(volatile uint32_t *)(SCB_BASE + 0xD0C))
#define SCB_SHPR2             (*(volatile uint32_t *)(SCB_BASE + 0xD1C))
#define SCB_SHPR3             (*(volatile uint32_t *)(SCB_BASE + 0xD20))

#define SCB_ICSR_PENDSTCLR    (1U << 25) /* Clear SysTick pending */
#define SCB_ICSR_PENDSVCLR    (1U << 27) /* Clear PendSV pending  */
#define SCB_ICSR_PENDSVSET    (1U << 28) /* Set PendSV pending    */

#define SCB_AIRCR_VECTKEY     (0x05FAU << 16)
#define SCB_AIRCR_SYSRESETREQ (1U << 2)

/* ------------------------------------------------------------------ */
/*  SysTick - 24-bit system tick timer                                */
/* ------------------------------------------------------------------ */
#define STK_RVR_MAX           0x00FFFFFFU
#define USART_BRR_MAX         0xFFFFU
#define STK_CSR               (*(volatile uint32_t *)(SYSTICK_BASE + 0x00))
#define STK_RVR               (*(volatile uint32_t *)(SYSTICK_BASE + 0x04))
#define STK_CVR               (*(volatile uint32_t *)(SYSTICK_BASE + 0x08))

#define STK_CSR_ENABLE        (1U << 0)
#define STK_CSR_TICKINT       (1U << 1) /* Interrupt on wraparound */
#define STK_CSR_CLKSOURCE     (1U << 2) /* 0 = external, 1 = core  */
#define STK_CSR_COUNTFLAG     (1U << 16)

#endif /* STM32C011XX_H */
