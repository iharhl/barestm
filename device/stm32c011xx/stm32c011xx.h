#ifndef STM32C011XX_H
#define STM32C011XX_H

/**
 * @file
 * @brief Minimal register map for STM32C011xx (Cortex-M0+).
 *
 * Only the registers needed by the current startup and low-layer
 * drivers are defined. Cortex-M core registers (SCB, NVIC, SysTick)
 * come from the arch layer's scs.h.
 */

#include <stdint.h>

#include "scs.h"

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

/** @brief I/O port registers live on the separate IOPORT bus. */
#define GPIOA_BASE     0x50000000U

/* ------------------------------------------------------------------ */
/*  RCC - Reset & Clock Control                                       */
/* ------------------------------------------------------------------ */
/**
 * @brief Core clock in Hz.
 *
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
#define RCC_CSR1_OFFSET    0x5CU
#define RCC_CSR2_OFFSET    0x60U

#define RCC_CR             (*(volatile uint32_t *)(RCC_BASE + RCC_CR_OFFSET))
#define RCC_IOPENR       (*(volatile uint32_t *)(RCC_BASE + RCC_IOPENR_OFFSET))
#define RCC_AHBENR       (*(volatile uint32_t *)(RCC_BASE + RCC_AHBENR_OFFSET))
#define RCC_APBENR1      (*(volatile uint32_t *)(RCC_BASE + RCC_APBENR1_OFFSET))
#define RCC_APBENR2      (*(volatile uint32_t *)(RCC_BASE + RCC_APBENR2_OFFSET))
#define RCC_CSR1         (*(volatile uint32_t *)(RCC_BASE + RCC_CSR1_OFFSET))
#define RCC_CSR2         (*(volatile uint32_t *)(RCC_BASE + RCC_CSR2_OFFSET))

/**
 * @name RCC_CR bit definitions
 * @{
 */
#define RCC_CR_HSION     (1U << 8)
#define RCC_CR_HSIRDY    (1U << 10)
/** @} */

/* RCC_AHBENR - AHB peripheral clock enable. */
/** @brief The CRC peripheral is on AHB; CRCEN is bit 12. */
#define RCC_AHBENR_CRCEN (1U << 12)

/** @brief RCC_IOPENR - I/O port clock enable. */
#define RCC_IOPENR_GPIOAEN        (1U << 0)

/** @brief RCC_APBENR2 - APB peripheral clock enable (USART1 is on APB2). */
#define RCC_APBENR2_USART1EN      (1U << 14)

#define RCC_APBENR1_WWDGEN        (1U << 11)
#define RCC_APBENR1_DBGEN         (1U << 27)

/**
 * @name RCC_CSR1 - LSE and RTC clock control
 * @{
 */
#define RCC_CSR1_LSEON            (1U << 0)
#define RCC_CSR1_LSERDY           (1U << 1)
#define RCC_CSR1_LSEBYP           (1U << 2)
#define RCC_CSR1_LSEDRV           (1U << 3) /**< bit 4 reserved, keep at 0 */
#define RCC_CSR1_LSECSSON         (1U << 5)
#define RCC_CSR1_LSECSSD          (1U << 6)
#define RCC_CSR1_RTCSEL_POS       8U
#define RCC_CSR1_RTCSEL_MASK      (3U << RCC_CSR1_RTCSEL_POS)
#define RCC_CSR1_RTCEN            (1U << 15)
#define RCC_CSR1_RTCRST           (1U << 16)
#define RCC_CSR1_LSCOEN           (1U << 24)
#define RCC_CSR1_LSCOSEL          (1U << 25)
/** @} */

/**
 * @name LSE abstractions for the RCC driver
 * Drive levels are register values within RCC_LSE_DRIVE_MASK.
 * @{
 */
#define RCC_LSE_REG               RCC_CSR1
#define RCC_LSE_ON                RCC_CSR1_LSEON
#define RCC_LSE_RDY               RCC_CSR1_LSERDY
#define RCC_LSE_BYP               RCC_CSR1_LSEBYP
#define RCC_LSE_DRIVE_MASK        RCC_CSR1_LSEDRV
#define RCC_LSE_DRIVE_MEDIUM_HIGH 0U
#define RCC_LSE_DRIVE_HIGH        RCC_CSR1_LSEDRV
#define RCC_LSE_DRIVE_DEFAULT     RCC_LSE_DRIVE_MEDIUM_HIGH
/** @} */

#define RCC_CSR2_RMVF             (1U << 23)
#define RCC_CSR2_OBLRSTF          (1U << 25)
#define RCC_CSR2_PINRSTF          (1U << 26)
#define RCC_CSR2_PWRRSTF          (1U << 27)
#define RCC_CSR2_SFTRSTF          (1U << 28)
#define RCC_CSR2_IWDGRSTF         (1U << 29)
#define RCC_CSR2_WWDGRSTF         (1U << 30)
#define RCC_CSR2_LPWRRSTF         (1U << 31)
#define RCC_CSR2_RESET_FLAGS      (0x7FU << 25)

/**
 * @name Reset-cause interface for bootdata
 * Every device pack defines these portable names as the registers behind them
 * are device-specific:
 *   RESET_FLAGS_REG              register holding the reset flags
 *   RESET_FLAGS_RMVF             bit that clears all the flags
 *   RESET_CAUSE_FROM_FLAGS()     flags -> RESET_CAUSE_* bits
 * @{
 */
#define RESET_FLAGS_REG           RCC_CSR2
#define RESET_FLAGS_RMVF          RCC_CSR2_RMVF
/** @} */

/**
 * @brief Map RCC_CSR2 reset flags to RESET_CAUSE_* bits.
 *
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
#define FLASH_ACR_PRFTEN       (1U << 3) /**< Prefetch buffer enable */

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
#define FLASH_CR_EOPIE         (1U << 24)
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
/**
 * @name GPIOA registers
 * STM32C011 GPIO registers use one two-bit mode field per pin.
 * @{
 */
#define GPIOA_MODER_OFFSET     0x00U
#define GPIOA_OTYPER_OFFSET    0x04U
#define GPIOA_PUPDR_OFFSET     0x0CU
#define GPIOA_IDR_OFFSET       0x10U
#define GPIOA_ODR_OFFSET       0x14U
#define GPIOA_BSRR_OFFSET      0x18U
#define GPIOA_AFRL_OFFSET      0x20U
#define GPIOA_AFRH_OFFSET      0x24U
/** @} */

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

/**
 * @name PA0 / PA1 alternate functions
 * AF4 includes USART1.
 * @{
 */
#define GPIOA_PA0_PIN        (1U << 0)
#define GPIOA_PA1_PIN        (1U << 1)
#define GPIOA_PA0_MODE_MASK  (3U << 0)
#define GPIOA_PA1_MODE_MASK  (3U << 2)
#define GPIOA_PA0_AFR_MASK   (0x0FU << 0)
#define GPIOA_PA1_AFR_MASK   (0x0FU << 4)
#define GPIOA_PA0_AF4        (4U << 0)
#define GPIOA_PA1_AF4        (4U << 4)
/** @} */

/* ------------------------------------------------------------------ */
/*  USART1                                                            */
/* ------------------------------------------------------------------ */
/**
 * @name USART1 registers
 * Register offsets follow the STM32C0 USART register map.
 * @{
 */
#define USART_CR1_OFFSET     0x00U
#define USART_CR2_OFFSET     0x04U
#define USART_CR3_OFFSET     0x08U
#define USART_BRR_OFFSET     0x0CU
#define USART_ISR_OFFSET     0x1CU
#define USART_ICR_OFFSET     0x20U
#define USART_RDR_OFFSET     0x24U
#define USART_TDR_OFFSET     0x28U
/** @} */

#define USART1_CR1   (*(volatile uint32_t *)(USART1_BASE + USART_CR1_OFFSET))
#define USART1_CR2   (*(volatile uint32_t *)(USART1_BASE + USART_CR2_OFFSET))
#define USART1_CR3   (*(volatile uint32_t *)(USART1_BASE + USART_CR3_OFFSET))
#define USART1_BRR   (*(volatile uint32_t *)(USART1_BASE + USART_BRR_OFFSET))
#define USART1_ISR   (*(volatile uint32_t *)(USART1_BASE + USART_ISR_OFFSET))
#define USART1_ICR   (*(volatile uint32_t *)(USART1_BASE + USART_ICR_OFFSET))
#define USART1_RDR   (*(volatile uint32_t *)(USART1_BASE + USART_RDR_OFFSET))
#define USART1_TDR   (*(volatile uint32_t *)(USART1_BASE + USART_TDR_OFFSET))

/**
 * @name USART_CR1 bits used by the polling driver
 * @{
 */
#define USART_CR1_UE (1U << 0)
#define USART_CR1_RE (1U << 2)
#define USART_CR1_TE (1U << 3)
#define USART_CR1_RXNEIE         (1U << 5)
#define USART_CR1_FIFOEN         (1U << 29)
/** @} */

/**
 * @name USART_ISR status bits
 * @{
 */
#define USART_ISR_PE             (1U << 0)
#define USART_ISR_FE             (1U << 1)
#define USART_ISR_NE             (1U << 2)
#define USART_ISR_ORE            (1U << 3)
#define USART_ISR_RXNE           (1U << 5)
#define USART_ISR_TC             (1U << 6)
#define USART_ISR_TXE            (1U << 7)
/** @} */

/** @brief USART_BRR is 16 bits wide. */
#define USART_BRR_MAX            0xFFFFU

/**
 * @name USART_ICR write-one-to-clear bits
 * @{
 */
#define USART_ICR_PECF           (1U << 0)
#define USART_ICR_FECF           (1U << 1)
#define USART_ICR_NECF           (1U << 2)
#define USART_ICR_ORECF          (1U << 3)
#define USART_ICR_TCCF           (1U << 6)
/** @} */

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
/*  Device IRQ numbers                                                */
/* ------------------------------------------------------------------ */
/**
 * @name Device IRQ numbers
 * Bit index in NVIC_ISER/ICER/ISPR/ICPR.
 * Same order as IRQ0-IRQ31 in vectors.c.
 * @{
 */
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
/** @} */

#endif /* STM32C011XX_H */
