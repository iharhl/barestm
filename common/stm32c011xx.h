#ifndef STM32C011XX_H
#define STM32C011XX_H

/*
 * Minimal register map for STM32C011F6 (Cortex-M0+).
 * Only the registers needed by the current startup and low-layer drivers are
 * defined. Expand this map as peripherals are added.
 */

#include <stdint.h>

/* ------------------------------------------------------------------ */
/*  Memory map                                                        */
/* ------------------------------------------------------------------ */
/* The bootloader and firmware share the same flash bus. */
#define FLASH_BASE              0x08000000U
#define FLASH_SIZE              0x00008000U /* 32 KB */
#define SRAM_BASE               0x20000000U
#define SRAM_SIZE               0x00001800U /* 6 KB */

/* ------------------------------------------------------------------ */
/*  Peripheral base addresses                                         */
/* ------------------------------------------------------------------ */
#define PERIPH_BASE             0x40000000U
#define RCC_BASE                (PERIPH_BASE + 0x00021000U)
#define FLASH_REG_BASE          (PERIPH_BASE + 0x00022000U)
#define CRC_BASE                (PERIPH_BASE + 0x00023000U)
#define USART1_BASE             (PERIPH_BASE + 0x00013800U)

/* I/O port registers live on the separate IOPORT bus. */
#define GPIOA_BASE              0x50000000U

/* Private-peripheral bus (SCB, NVIC, SysTick). */
#define SCB_BASE                0xE000E000U
#define NVIC_BASE               0xE000E100U
#define SYSTICK_BASE            0xE000E010U

/* ------------------------------------------------------------------ */
/*  RCC - Reset & Clock Control                                       */
/* ------------------------------------------------------------------ */
/*
 * After reset the HSI48 oscillator is selected as HSISYS. The reset value
 * of HSIDIV is /4, so the core starts at 12 MHz. This project does not
 * change the clock source during bootloader startup.
 */

#define RCC_CR_OFFSET           0x00U
#define RCC_ICSCR_OFFSET        0x04U
#define RCC_CFGR_OFFSET         0x08U
#define RCC_IOPENR_OFFSET       0x34U
#define RCC_AHBENR_OFFSET       0x38U
#define RCC_APBENR1_OFFSET      0x3CU
#define RCC_APBENR2_OFFSET      0x40U

#define RCC_CR                  (*(volatile uint32_t *)(RCC_BASE + RCC_CR_OFFSET))
#define RCC_ICSCR               (*(volatile uint32_t *)(RCC_BASE + RCC_ICSCR_OFFSET))
#define RCC_CFGR                (*(volatile uint32_t *)(RCC_BASE + RCC_CFGR_OFFSET))
#define RCC_IOPENR              (*(volatile uint32_t *)(RCC_BASE + RCC_IOPENR_OFFSET))
#define RCC_AHBENR              (*(volatile uint32_t *)(RCC_BASE + RCC_AHBENR_OFFSET))
#define RCC_APBENR1             (*(volatile uint32_t *)(RCC_BASE + RCC_APBENR1_OFFSET))
#define RCC_APBENR2             (*(volatile uint32_t *)(RCC_BASE + RCC_APBENR2_OFFSET))

/* RCC_CR bit definitions. */
#define RCC_CR_HSION            (1U << 8)    /* Enable HSI48 oscillator */
#define RCC_CR_HSIRDY           (1U << 10)   /* HSI48 ready flag        */
#define RCC_CR_HSIDIV_MASK      (7U << 11)   /* HSI48 divider           */
#define RCC_CR_HSIDIV_1         (0U << 11)
#define RCC_CR_HSIDIV_2         (1U << 11)
#define RCC_CR_HSIDIV_4         (2U << 11)
#define RCC_CR_HSIDIV_8         (3U << 11)
#define RCC_CR_HSIDIV_16        (4U << 11)
#define RCC_CR_HSIDIV_32        (5U << 11)
#define RCC_CR_HSIDIV_64        (6U << 11)
#define RCC_CR_HSIDIV_128       (7U << 11)
#define RCC_CR_HSEON            (1U << 16)   /* Enable external HSE     */
#define RCC_CR_HSERDY           (1U << 17)   /* HSE ready flag          */

/* RCC_AHBENR - AHB peripheral clock enable. */
/* The CRC peripheral is on AHB; CRCEN is bit 12. */
#define RCC_AHBENR_CRCEN        (1U << 12)

/* RCC_IOPENR - I/O port clock enable. */
#define RCC_IOPENR_GPIOAEN      (1U << 0)

/* RCC_APBENR2 - APB peripheral clock enable (USART1 is on APB2). */
#define RCC_APBENR2_USART1EN    (1U << 14)

/* RCC_CFGR system clock selection and status fields. */
#define RCC_CFGR_SW_MASK        (7U << 0)
#define RCC_CFGR_SW_HSISYS      (0U << 0)    /* HSI48 divided by HSIDIV */
#define RCC_CFGR_SW_HSE         (1U << 0)
#define RCC_CFGR_SW_LSI         (3U << 0)
#define RCC_CFGR_SW_LSE         (4U << 0)

#define RCC_CFGR_SWS_MASK       (7U << 3)
#define RCC_CFGR_SWS_HSISYS     (0U << 3)
#define RCC_CFGR_SWS_HSE        (1U << 3)
#define RCC_CFGR_SWS_LSI        (3U << 3)
#define RCC_CFGR_SWS_LSE        (4U << 3)

/* ------------------------------------------------------------------ */
/*  FLASH controller                                                  */
/* ------------------------------------------------------------------ */
/* Wait states must match the core clock speed:
     0 WS  ->  0 - 24 MHz
     1 WS  -> 24 - 48 MHz
   After reset the core runs at 12 MHz, so 0 WS is correct. Any future
   clock configuration that raises the core above 24 MHz must set
   LATENCY_1 before switching sources. */

#define FLASH_ACR               (*(volatile uint32_t *)(FLASH_REG_BASE + 0x00))

#define FLASH_ACR_LATENCY_MASK  (7U << 0)
#define FLASH_ACR_LATENCY_0     (0U << 0)
#define FLASH_ACR_LATENCY_1     (1U << 0)
#define FLASH_ACR_PRFTEN        (1U << 3)   /* Prefetch buffer enable  */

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
 *   then b2, then b1, then b0 — the REVERSE of their memory order.
 *
 *   To match a byte-by-byte CRC, the C driver (drivers/crc.c) and the
 *   Python header generator MUST both use the SAME word-based algorithm.
 */

#define CRC_DR                  (*(volatile uint32_t *)(CRC_BASE + 0x00))
#define CRC_IDR                 (*(volatile uint32_t *)(CRC_BASE + 0x04))
#define CRC_CR                  (*(volatile uint32_t *)(CRC_BASE + 0x08))
#define CRC_INIT                (*(volatile uint32_t *)(CRC_BASE + 0x10))
#define CRC_POL                 (*(volatile uint32_t *)(CRC_BASE + 0x14))

/* CRC_CR bit definitions. */
#define CRC_CR_RESET            (1U << 0)   /* write 1 to reload CRC_INIT  */
#define CRC_CR_POLYSIZE         (3U << 3)   /* polynomial size field       */
#define CRC_CR_POLYSIZE_32      (0U << 3)   /* 32-bit polynomial           */
#define CRC_CR_POLYSIZE_16      (1U << 3)   /* 16-bit polynomial           */
#define CRC_CR_POLYSIZE_8       (2U << 3)   /* 8-bit polynomial            */
#define CRC_CR_POLYSIZE_7       (3U << 3)   /* 7-bit polynomial            */
#define CRC_CR_REV_IN           (3U << 5)   /* input bit reversal field    */
#define CRC_CR_REV_IN_BYTE      (1U << 5)   /* reverse bits in each byte   */
#define CRC_CR_REV_IN_HALF      (2U << 5)   /* reverse bits in each half   */
#define CRC_CR_REV_IN_WORD      (3U << 5)   /* reverse all 32 bits         */
#define CRC_CR_REV_OUT          (1U << 7)   /* reverse all 32 output bits  */

/* ------------------------------------------------------------------ */
/*  GPIOA                                                            */
/* ------------------------------------------------------------------ */
/* STM32C011 GPIO registers use one two-bit mode field per pin. */
#define GPIOA_MODER_OFFSET      0x00U
#define GPIOA_OTYPER_OFFSET     0x04U
#define GPIOA_OSPEEDR_OFFSET    0x08U
#define GPIOA_PUPDR_OFFSET      0x0CU
#define GPIOA_AFRL_OFFSET       0x20U

#define GPIOA_MODER             (*(volatile uint32_t *)(GPIOA_BASE + GPIOA_MODER_OFFSET))
#define GPIOA_OTYPER            (*(volatile uint32_t *)(GPIOA_BASE + GPIOA_OTYPER_OFFSET))
#define GPIOA_OSPEEDR           (*(volatile uint32_t *)(GPIOA_BASE + GPIOA_OSPEEDR_OFFSET))
#define GPIOA_PUPDR             (*(volatile uint32_t *)(GPIOA_BASE + GPIOA_PUPDR_OFFSET))
#define GPIOA_AFRL              (*(volatile uint32_t *)(GPIOA_BASE + GPIOA_AFRL_OFFSET))

#define GPIO_MODER_INPUT        0U
#define GPIO_MODER_OUTPUT       1U
#define GPIO_MODER_ALTERNATE    2U
#define GPIO_MODER_ANALOG       3U

/* USART1 TX/RX use AF4 on PA0/PA1. */
#define GPIOA_PA0_PIN           (1U << 0)
#define GPIOA_PA1_PIN           (1U << 1)
#define GPIOA_PA0_MODE_MASK     (3U << 0)
#define GPIOA_PA1_MODE_MASK     (3U << 2)
#define GPIOA_PA0_AFR_MASK      (0x0FU << 0)
#define GPIOA_PA1_AFR_MASK      (0x0FU << 4)
#define GPIOA_PA0_AF4           (4U << 0)
#define GPIOA_PA1_AF4           (4U << 4)

/* ------------------------------------------------------------------ */
/*  USART1                                                            */
/* ------------------------------------------------------------------ */
/* Register offsets follow the STM32C0 USART register map. */
#define USART_CR1_OFFSET        0x00U
#define USART_CR2_OFFSET        0x04U
#define USART_CR3_OFFSET        0x08U
#define USART_BRR_OFFSET        0x0CU
#define USART_RQR_OFFSET        0x18U
#define USART_ISR_OFFSET        0x1CU
#define USART_ICR_OFFSET        0x20U
#define USART_RDR_OFFSET        0x24U
#define USART_TDR_OFFSET        0x28U

#define USART1_CR1              (*(volatile uint32_t *)(USART1_BASE + USART_CR1_OFFSET))
#define USART1_CR2              (*(volatile uint32_t *)(USART1_BASE + USART_CR2_OFFSET))
#define USART1_CR3              (*(volatile uint32_t *)(USART1_BASE + USART_CR3_OFFSET))
#define USART1_BRR              (*(volatile uint32_t *)(USART1_BASE + USART_BRR_OFFSET))
#define USART1_RQR              (*(volatile uint32_t *)(USART1_BASE + USART_RQR_OFFSET))
#define USART1_ISR              (*(volatile uint32_t *)(USART1_BASE + USART_ISR_OFFSET))
#define USART1_ICR              (*(volatile uint32_t *)(USART1_BASE + USART_ICR_OFFSET))
#define USART1_RDR              (*(volatile uint32_t *)(USART1_BASE + USART_RDR_OFFSET))
#define USART1_TDR              (*(volatile uint32_t *)(USART1_BASE + USART_TDR_OFFSET))

/* USART_CR1 bits used by the polling driver. */
#define USART_CR1_UE            (1U << 0)
#define USART_CR1_RE            (1U << 2)
#define USART_CR1_TE            (1U << 3)
#define USART_CR1_M0            (1U << 12)
#define USART_CR1_OVER8         (1U << 15)
#define USART_CR1_FIFOEN        (1U << 29)

/* USART_ISR status bits. FIFO mode remains disabled, so TXE/RXNE apply. */
#define USART_ISR_PE            (1U << 0)
#define USART_ISR_FE            (1U << 1)
#define USART_ISR_NE            (1U << 2)
#define USART_ISR_ORE           (1U << 3)
#define USART_ISR_RXNE          (1U << 5)
#define USART_ISR_TC            (1U << 6)
#define USART_ISR_TXE           (1U << 7)

/* USART_ICR write-one-to-clear bits. */
#define USART_ICR_PECF          (1U << 0)
#define USART_ICR_FECF          (1U << 1)
#define USART_ICR_NECF          (1U << 2)
#define USART_ICR_ORECF         (1U << 3)
#define USART_ICR_TCCF          (1U << 6)

/* ------------------------------------------------------------------ */
/*  NVIC - Nested Vectored Interrupt Controller                       */
/* ------------------------------------------------------------------ */
/* The M0+ has 1 word per function (ISER/ICER/ISPR/ICPR, covering all
   32 IRQ lines 0-31 in a single 32-bit register) and 8 IPR registers.*/
#define NVIC_ISER               ((volatile uint32_t *)(NVIC_BASE + 0x000))
#define NVIC_ICER               ((volatile uint32_t *)(NVIC_BASE + 0x080))
#define NVIC_ISPR               ((volatile uint32_t *)(NVIC_BASE + 0x100))
#define NVIC_ICPR               ((volatile uint32_t *)(NVIC_BASE + 0x180))
#define NVIC_IPR                ((volatile uint32_t *)(NVIC_BASE + 0x300))

/* ------------------------------------------------------------------ */
/*  SCB - System Control Block                                        */
/* ------------------------------------------------------------------ */
#define SCB_VTOR                (*(volatile uint32_t *)(SCB_BASE + 0xD08))
#define SCB_SCR                 (*(volatile uint32_t *)(SCB_BASE + 0xD10))
#define SCB_ICSR                (*(volatile uint32_t *)(SCB_BASE + 0xD04))

#define SCB_ICSR_PENDSTCLR      (1U << 25)   /* Clear SysTick pending */
#define SCB_ICSR_PENDSVCLR      (1U << 27)   /* Clear PendSV pending  */

/* ------------------------------------------------------------------ */
/*  Core Debug                                                        */
/* ------------------------------------------------------------------ */
/* Present on Cortex-M0+; used to detect an attached debugger. */
#define DHCSR                   (*(volatile uint32_t *)(SCB_BASE + 0xDF0))
#define DHCSR_C_DEBUGEN         (1U << 0)    /* Halting debug enabled  */

/* ------------------------------------------------------------------ */
/*  SysTick - 24-bit system tick timer                                */
/* ------------------------------------------------------------------ */
#define SYST_CSR                (*(volatile uint32_t *)(SYSTICK_BASE + 0x00))
#define SYST_RVR                (*(volatile uint32_t *)(SYSTICK_BASE + 0x04))
#define SYST_CVR                (*(volatile uint32_t *)(SYSTICK_BASE + 0x08))

#define SYST_CSR_ENABLE         (1U << 0)
#define SYST_CSR_TICKINT        (1U << 1)   /* Interrupt on wraparound */
#define SYST_CSR_CLKSOURCE      (1U << 2)   /* 0 = external, 1 = core  */

#endif /* STM32C011XX_H */
