# STM32C011F6 hardware reference

Register maps, field tables and practical notes for the C011F6. Field tables use
**Bits | Name | Type | Function**, including value encodings, side effects and reserved ranges. Each register has its
own complete layout; alternate modes remain separate.
Access conventions below explain types such as `rw` and `rc_w1`. Search exact symbols:

```sh
rg -n 'GPIOx_BSRR|USART_ICR|COUNTFLAG' docs/reference/topics
```

Start with device capabilities and the memory map, then follow the subsystem you
are working on. The reference covers C011 peripherals and Cortex-M0+ core registers;
package-dependent pins and family-specific restrictions are noted on each page.
Use the register index within each topic to jump to a specific layout. Source links
beside registers support checking operating sequences and timing diagrams.

## Device basics

- [C011 device capabilities](topics/device.md)
- [Register access conventions](topics/conventions.md)
- [Memory and bus architecture](topics/memory.md)
- [Boot modes](topics/boot.md)
- [Package pins and alternate functions](topics/pins.md)
- [Package drawings and ordering](topics/package.md)
- [Electrical and timing constraints](topics/electrical.md)

## CPU, exceptions and interrupts

- [Core conventions and overview](topics/core-conventions.md)
- [CPU registers, stacks and privilege](topics/cpu.md)
- [Cortex-M0+ instruction set](topics/instructions.md)
- [Core memory ordering](topics/core-memory.md)
- [Memory protection unit](topics/core-mpu.md)
- [Exceptions and faults](topics/exceptions.md)
- [NVIC](topics/nvic.md)
- [System control block](topics/scb.md)
- [Device interrupt assignments](topics/device-interrupts.md)
- [EXTI](topics/exti.md)

## Clocks and power

- [Reset and clocks](topics/rcc.md)
- [Power control](topics/pwr.md)
- [Core sleep and wakeup](topics/core-power.md)

## GPIO and data movement

- [GPIO](topics/gpio.md)
- [System configuration](topics/syscfg.md)
- [Peripheral interconnect](topics/interconnect.md)
- [DMA1](topics/dma.md)
- [DMAMUX](topics/dmamux.md)

## Timers and watchdogs

- [SysTick](topics/systick.md)
- [Peripheral timer setup and behavior](topics/timers.md)
- [TIM1](topics/tim1.md)
- [TIM3](topics/tim3.md)
- [TIM14](topics/tim14.md)
- [TIM16 and TIM17](topics/tim16-17.md)
- [Infrared timer interface](topics/irtim.md)
- [RTC](topics/rtc.md)
- [Independent watchdog](topics/iwdg.md)
- [Window watchdog](topics/wwdg.md)

## Communication

- [USART1 and USART2](topics/usart.md)
- [SPI1 and I2S1](topics/spi.md)
- [I2C1](topics/i2c.md)

## Analog, storage and diagnostics

- [ADC](topics/adc.md)
- [Flash and option bytes](topics/flash.md)
- [CRC](topics/crc.md)
- [Device identity and calibration](topics/signature.md)
- [Debug support](topics/debug.md)

## Maintaining this reference

[Known discrepancies](REVIEW.md) · [Editing and validation](MAINTENANCE.md)

The original manuals stay local. This directory contains curated text, with no
rendered images or copied PDF extracts. Small source links are provided at the
bottom of each topic for checking details.
