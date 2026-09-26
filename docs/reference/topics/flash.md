# Flash and option bytes — register reference

Base: `0x40022000`. Main Flash programs in aligned 64-bit double words. Read
accesses can stall during program/erase. These tables describe ordinary access,
status and programming controls; protection and option-byte changes have separate
unlock and sequencing rules (ch 4.4–4.5).

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [FLASH_ACR](#flash_acr) | Set Flash latency, prefetch, instruction cache and access controls. | ch 4.7.1 |
| [FLASH_KEYR](#flash_keyr) | Unlock Flash programming and erase controls. | ch 4.7.2 |
| [FLASH_OPTKEYR](#flash_optkeyr) | Unlock option-byte programming controls. | ch 4.7.3 |
| [FLASH_SR](#flash_sr) | Read busy/error status and acknowledge operation flags. | ch 4.7.4 |
| [FLASH_CR](#flash_cr) | Select and start programming/erase operations, then lock controls. | ch 4.7.5 |
| [FLASH_OPTR](#flash_optr) | Configure boot, reset, protection and watchdog option bytes. | ch 4.7.6 |
| [FLASH_PCROP1ASR](#flash_pcrop1asr) | Set the start of proprietary-code read-protection area A. | ch 4.7.7 |
| [FLASH_PCROP1AER](#flash_pcrop1aer) | Set the end of proprietary-code read-protection area A. | ch 4.7.8 |
| [FLASH_WRP1AR](#flash_wrp1ar) | Set the write-protected page range for area A. | ch 4.7.9 |
| [FLASH_WRP1BR](#flash_wrp1br) | Set the write-protected page range for area B. | ch 4.7.10 |
| [FLASH_PCROP1BSR](#flash_pcrop1bsr) | Set the start of proprietary-code read-protection area B. | ch 4.7.11 |
| [FLASH_PCROP1BER](#flash_pcrop1ber) | Set the end of proprietary-code read-protection area B. | ch 4.7.12 |
| [FLASH_SECR](#flash_secr) | Configure the securable Flash area and boot lock. | ch 4.7.13 |

## Registers

### FLASH_ACR

Offset: `0x000`. Reset: `0b0000 0000 0000 010X 0000 0110 0000 0000`. [RM0490 ch 4.7.1](../../stm32c0-ref-manual.pdf#page=77).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:19 | Reserved | — | Reserved; preserve the reset value. |
| 18 | `DBG_SWEN` | rw | Debug access software enable.<br>`0`: Debugger disabled<br>`1`: Debugger enabled<br>Software may use this bit to enable/disable the debugger read access. |
| 17 | Reserved | — | Reserved; preserve the reset value. |
| 16 | `EMPTY` | rw | Main flash memory area empty.<br>`0`: Main flash memory area programmed<br>`1`: Main flash memory area empty The bit can be set and reset by software.<br>This bit indicates whether the first location of the main flash memory area was read as erased or as programmed during OBL. It is not affected by the system reset. |
| 15:12 | Reserved | — | Reserved; preserve the reset value. |
| 11 | Reserved | — | Reserved on C011 (family field `ICRST`); preserve the reset value. |
| 10 | Reserved | — | Reserved; preserve the reset value. |
| 9 | `ICEN` | rw | CPU Instruction cache enable.<br>`0`: CPU Instruction cache is disabled<br>`1`: CPU Instruction cache is enabled |
| 8 | `PRFTEN` | rw | CPU Prefetch enable.<br>`0`: CPU Prefetch disabled<br>`1`: CPU Prefetch enabled |
| 7:3 | Reserved | — | Reserved; preserve the reset value. |
| 2:0 | `LATENCY` | rw | Flash memory access latency.<br>`000`: Zero wait states<br>`001`: One wait state<br>`Other`: Reserved A new write into the bitfield becomes effective when it returns the same value upon read.<br>The value in this bitfield represents the number of CPU wait states when accessing the flash memory. |

### FLASH_KEYR

Offset: `0x008`. Reset: `0x0000 0000`. [RM0490 ch 4.7.2](../../stm32c0-ref-manual.pdf#page=78).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | `KEY` | w | Unlock Flash programming/erase controls by writing `0x45670123`, then `0xCDEF89AB` consecutively. Use the documented unlock/program/lock sequence; a key write does not itself program memory. |

### FLASH_OPTKEYR

Offset: `0x00C`. Reset: `0x0000 0000`. [RM0490 ch 4.7.3](../../stm32c0-ref-manual.pdf#page=78).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | `OPTKEY` | w | Unlock option-byte controls by writing `0x08192A3B`, then `0x4C5D6E7F` consecutively. Option programming and reload are separate actions. |

### FLASH_SR

Offset: `0x010`. Reset: `0x000X 0000`. [RM0490 ch 4.7.4](../../stm32c0-ref-manual.pdf#page=79).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:19 | Reserved | — | Reserved; preserve the reset value. |
| 18 | `CFGBSY` | r | Programming or erase configuration busy.<br>This flag is set and reset by hardware. For flash program operation, it is set when the first word is sent, and cleared after the second word is sent when the operation completes or ends with an error. For flash erase operation, it is set when setting the STRT bit of the FLASH_CR register and cleared when the operation completes or ends with an error. When set, a programming or erase operation is ongoing and the corresponding settings in the FLASH control register (FLASH_CR) are used (busy) and cannot be changed. Any other flash operation launch must be postponed. When cleared, the programming and erase settings in the FLASH control register (FLASH_CR) can be modified. The CFGBSY bit is also set when attempting to write locked flash memory (with the first byte sent). When the CFGBSY bit is set, writing into the FLASH_CR register causes HardFault.To clear the CFGBSY bit, send a double word to the flash memory and wait until the access is finished (otherwise the CFGBSY bit remains set). |
| 17 | Reserved | — | Reserved; preserve the reset value. |
| 16 | `BSY1` | r | Busy.<br>Set at the beginning of the flash memory operation, and cleared when the operation finishes or when an error occurs. |
| 15 | `OPTVERR` | rc_w1 | Option and Engineering bits loading validity error.<br>Set by hardware when the options and engineering bits read may not be the one configured by the user or production. If options and engineering bits haven't been properly loaded, OPTVERR is set again after each system reset. Cleared by writing 1. |
| 14 | `RDERR` | rc_w1 | PCROP read error.<br>Set by hardware when an address to be read belongs to a read protected area of the flash memory (PCROP protection). Cleared by writing 1. |
| 13:10 | Reserved | — | Reserved; preserve the reset value. |
| 9 | `FASTERR` | rc_w1 | Fast programming error.<br>Set by hardware when a fast programming sequence (activated by FSTPG) is interrupted due to an error (alignment, size, write protection or data miss). Cleared by writing 1. |
| 8 | `MISSERR` | rc_w1 | Fast programming data miss error.<br>In Fast programming mode, 32 double words (256 bytes) must be sent to flash memory successively, and the new data must be sent to the logic control before the current data is fully programmed. MISSERR is set by hardware when the new data is not present in time. Cleared by writing 1. |
| 7 | `PGSERR` | rc_w1 | Programming sequence error.<br>Set by hardware when a write access to the flash memory is performed by the code while PG or FSTPG have not been set previously. Cleared by writing 1. |
| 6 | `SIZERR` | rc_w1 | Size error.<br>Cleared by writing 1. |
| 5 | `PGAERR` | rc_w1 | Programming alignment error.<br>Set by hardware when the data to program cannot be contained in the same double word (64-bit) flash memory in case of standard programming, or if there is a change of page during fast programming. Cleared by writing 1. |
| 4 | `WRPERR` | rc_w1 | Write protection error.<br>Set by hardware when an address to be erased/programmed belongs to a write-protected part (by WRP, PCROP or RDP level 1) of the flash memory. Cleared by writing 1. |
| 3 | `PROGERR` | rc_w1 | Programming error.<br>Set by hardware when a double-word address to be programmed contains a value different from '0xFFFF FFFF' before programming, except if the data to write is '0x0000 0000'. Cleared by writing 1. |
| 2 | Reserved | — | Reserved; preserve the reset value. |
| 1 | `OPERR` | rc_w1 | Operation error.<br>Set only if error interrupts are enabled (ERRIE=1). Cleared by writing '1'. |
| 0 | `EOP` | rc_w1 | End of operation.<br>Set only if the end of operation interrupts are enabled (EOPIE=1). Cleared by writing 1. |

### FLASH_CR

Offset: `0x014`. Reset: `0xC000 0000`. [RM0490 ch 4.7.5](../../stm32c0-ref-manual.pdf#page=81).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `LOCK` | rs | FLASH_CR Lock.<br>Set only. It is cleared by hardware after detecting the unlock sequence. In case of an unsuccessful unlock operation, this bit remains set until the next system reset. |
| 30 | `OPTLOCK` | rs | Options Lock.<br>Set only. Cleared by hardware after detecting the unlock sequence. The LOCK bit must be cleared before doing the unlock sequence for OPTLOCK bit. In case of an unsuccessful unlock operation, this bit remains set until the next reset. |
| 29 | Reserved | — | Reserved; preserve the reset value. |
| 28 | `SEC_PROT` | rw | Securable memory area protection enable.<br>`0`: Disable (securable area accessible)<br>`1`: Enable (securable area not accessible) possible to set only by software and to clear only through a system reset.<br>This bit enables the protection on securable area, provided that a non-null securable memory area size (SEC_SIZE[4:0]) is defined in option bytes. |
| 27 | `OBL_LAUNCH` | rc_w1 | Option byte load launch.<br>It is automatically cleared upon the completion of the load. The bit cannot be cleared by software. It cannot be written as long as OPTLOCK is set. |
| 26 | `RDERRIE` | rw | PCROP read error interrupt enable.<br>`0`: Disable<br>`1`: Enable<br>This bit enables the interrupt generation upon setting the RDERR flag in the FLASH_SR register. |
| 25 | `ERRIE` | rw | Error interrupt enable.<br>`0`: Disable<br>`1`: Enable<br>This bit enables the interrupt generation upon setting the OPERR flag in the FLASH_SR register. |
| 24 | `EOPIE` | rw | End-of-operation interrupt enable.<br>`0`: Disable<br>`1`: Enable<br>This bit enables the interrupt generation upon setting the EOP flag in the FLASH_SR register. |
| 23:19 | Reserved | — | Reserved; preserve the reset value. |
| 18 | `FSTPG` | rw | Fast programming enable.<br>`0`: Disable<br>`1`: Enable |
| 17 | `OPTSTRT` | rs | Start of modification of option bytes.<br>Set only by software, and is cleared when the BSY1 bit is cleared in FLASH_SR. |
| 16 | `STRT` | rs | Start erase operation.<br>Possible to set only by software and to clear only by hardware. The hardware clears it when one of BSY1 and BSY2 flags in the FLASH_SR register transits to zero. |
| 15:10 | Reserved | — | Reserved; preserve the reset value. |
| 9:3 | `PNB` | rw | Page number selection.<br>`0x00`: Page 0<br>`0x01`: Page 1 ..<br>`0x7F`: Page 127<br>These bits select the page to erase: |
| 2 | `MER1` | rw | Mass erase.<br>When set, this bit triggers the mass erase, that is, all user pages. |
| 1 | `PER` | rw | Page erase enable.<br>`0`: Disable<br>`1`: Enable |
| 0 | `PG` | rw | Flash memory programming enable.<br>`0`: Disable<br>`1`: Enable |

### FLASH_OPTR

Offset: `0x020`. Reset: `0xXXXX XXXX`. [RM0490 ch 4.7.6](../../stm32c0-ref-manual.pdf#page=83).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | Reserved | — | Reserved on C011 (family field `FDCAN_BL_CK`); preserve the reset value. |
| 29 | `IRHEN` | rw | Internal reset holder enable bit.<br>`0`: Internal resets are propagated as simple pulse on NRST pin<br>`1`: Internal resets drives NRST pin low until it is seen as low level |
| 28:27 | `NRST_MODE` | rw | PF2-NRST pin configuration.<br>`00`: Reserved<br>`01`: Reset input only: a low level on the NRST pin generates system reset; internal RESET is not propagated to the NRST pin.<br>`10`: PF2 GPIO: only internal RESET is possible<br>`11`: Bidirectional reset: the NRST pin is configured in reset input/output (legacy) mode |
| 26 | `NBOOT0` | rw | NBOOT0 option bit.<br>`0`: NBOOT0 = 0<br>`1`: NBOOT0 = 1 |
| 25 | `NBOOT1` | rw | NBOOT1 boot configuration.<br>Together with the BOOT0 pin or NBOOT0 option bit (depending on NBOOT_SEL option bit configuration), this bit selects boot mode from the main flash memory, SRAM, or the system memory. |
| 24 | `NBOOT_SEL` | rw | BOOT0 signal source selection.<br>`0`: BOOT0 pin (legacy mode)<br>`1`: NBOOT0 option bit<br>This bit defines the source of the BOOT0 signal. |
| 23 | `SECURE_MUXING_EN` | rw | Multiple-bonding security.<br>`0`: Disable<br>`1`: Enable If the software sets one of the I/Os connected to the same pin as active by configuring the SYSCFG_CFGR3 register, enabling this bit automatically forces the other I/Os in digital input mode, regardless of their software configuration. When the bit is disabled, the SYSCFG_CFGR3 register setting is ignored, all GPIOs linked to a given pin are active and can be set in the mode specified by the corresponding GPIOx_MODER register. The user software must ensure that there is no conflict between GPIOs.<br>The bit allows enabling automatic I/O configuration to prevent conflicts on I/Os connected (bonded) onto the same pin. |
| 22 | `RAM_PARITY_CHECK` | rw | SRAM parity check control enable/disable.<br>`0`: Enable<br>`1`: Disable |
| 21 | `HSE_NOT_REMAPPED` | rw | HSE remapping enable/disable.<br>`0`: Enable<br>`1`: Disable On packages with less than 48 pins, the remapping is always enabled (PF0-OSC_IN/PF1- OSC_OUT are not available), regardless of this bit. As all STM32C011xx packages have less than 48 pins, this bit is only applicable to STM32C031xx.<br>When cleared, the bit remaps the HSE clock source from PF0-OSC_IN/PF1-OSC_OUT pins to PC14-OSCX_IN/PC15-OSCX_OUT. Thus PC14-OSCX_IN/PC15-OSCX_OUT are shared by both LSE and HSE and the two clock sources cannot be use simultaneously. On 48 pins packages, when HSE_NOT_REMAPPED is reset, HSE cannot be used in bypass mode. Refer to product errata sheet for more details. |
| 20 | Reserved | — | Reserved; preserve the reset value. |
| 19 | `WWDG_SW` | rw | Window watchdog selection.<br>`0`: Hardware window watchdog<br>`1`: Software window watchdog |
| 18 | `IWDG_STDBY` | rw | Independent watchdog counter freeze in Standby mode.<br>`0`: Independent watchdog counter is frozen in Standby mode<br>`1`: Independent watchdog counter is running in Standby mode |
| 17 | `IWDG_STOP` | rw | Independent watchdog counter freeze in Stop mode.<br>`0`: Independent watchdog counter is frozen in Stop mode<br>`1`: Independent watchdog counter is running in Stop mode |
| 16 | `IWDG_SW` | rw | Independent watchdog selection.<br>`0`: Hardware independent watchdog<br>`1`: Software independent watchdog |
| 15 | `NRST_SHDW` | rw | Reset generation upon entering Shutdown mode.<br>`0`: Reset generated<br>`1`: Reset not generated |
| 14 | `NRST_STDBY` | rw | Reset generation upon entering Standby mode.<br>`0`: Reset generated<br>`1`: Reset not generated |
| 13 | `NRST_STOP` | rw | Reset generation upon entering Stop mode.<br>`0`: Reset generated<br>`1`: Reset not generated |
| 12:11 | `BORF_LEV` | rw | BOR threshold at falling VDD supply.<br>`00`: BOR falling level 1 with threshold around 2.0 V<br>`01`: BOR falling level 2 with threshold around 2.2 V<br>`10`: BOR falling level 3 with threshold around 2.5 V<br>`11`: BOR falling level 4 with threshold around 2.8 V<br>Falling VDD crossings this threshold activates the reset signal. |
| 10:9 | `BORR_LEV` | rw | BOR threshold at rising VDD supply.<br>`00`: BOR rising level 1 with threshold around 2.1 V<br>`01`: BOR rising level 2 with threshold around 2.3 V<br>`10`: BOR rising level 3 with threshold around 2.6 V<br>`11`: BOR rising level 4 with threshold around 2.9 V<br>Rising VDD crossings this threshold releases the reset signal. |
| 8 | `BOR_EN` | rw | Brown out reset enable.<br>`0`: Configurable brown out reset disabled, power-on reset defined by POR/PDR levels<br>`1`: Configurable brown out reset enabled, values of BORR_LEV and BORF_LEV taken into account |
| 7:0 | `RDP` | rw | Read protection level.<br>`0xAA`: Level 0, read protection not active<br>`0xCC`: Level 2, chip read protection active<br>`Other`: Level 1, memories read protection active |

### FLASH_PCROP1ASR

Offset: `0x024`. Reset: `0b0000 0000 0000 0000 0000 000X XXXX XXXX`. [RM0490 ch 4.7.7](../../stm32c0-ref-manual.pdf#page=85).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:9 | Reserved | — | Reserved; preserve the reset value. |
| 8:0 | `PCROP1A_STRT` | rw | PCROP1A area start offset.<br>Contains the offset of the first subpage of the PCROP1A area. The number of effective bits depends on the size of the flash memory in the device. |

### FLASH_PCROP1AER

Offset: `0x028`. Reset: `0bX000 0000 0000 0000 0000 000X XXXX XXXX`. [RM0490 ch 4.7.8](../../stm32c0-ref-manual.pdf#page=86).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `PCROP_RDP` | rs | PCROP area erase upon RDP level regression.<br>`0`: Not erased<br>`1`: Erased The software can only set this bit. It is automatically reset upon mass erase following the RDP regression from level 1 to level 0.<br>This bit determines whether the PCROP area (and the totality of the PCROP area boundary pages) is erased by the mass erase triggered by the RDP level regression from level 1 to level 0: |
| 30:9 | Reserved | — | Reserved; preserve the reset value. |
| 8:0 | `PCROP1A_END` | rw | PCROP1A area end offset.<br>Contains the offset of the last subpage of the PCROP1A area. The number of effective bits depends on the size of the flash memory in the device. |

### FLASH_WRP1AR

Offset: `0x02C`. Reset: `0b0000 0000 0XXX XXXX 0000 0000 0XXX XXXX`. [RM0490 ch 4.7.9](../../stm32c0-ref-manual.pdf#page=86).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:23 | Reserved | — | Reserved; preserve the reset value. |
| 22:16 | `WRP1A_END` | rw | WRP area A end offset.<br>This bitfield contains the offset of the last page of the WRP area A. The number of effective bits depends on the size of the flash memory in the device. |
| 15:7 | Reserved | — | Reserved; preserve the reset value. |
| 6:0 | `WRP1A_STRT` | rw | WRP area A start offset.<br>This bitfield contains the offset of the first page of the WRP area A. The number of effective bits depends on the size of the flash memory in the device. |

### FLASH_WRP1BR

Offset: `0x030`. Reset: `0b0000 0000 0XXX XXXX 0000 0000 0XXX XXXX`. [RM0490 ch 4.7.10](../../stm32c0-ref-manual.pdf#page=87).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:23 | Reserved | — | Reserved; preserve the reset value. |
| 22:16 | `WRP1B_END` | rw | WRP area B end offset.<br>This bitfield contains the offset of the last page of the WRP area B. The number of effective bits depends on the size of the flash memory in the device. |
| 15:7 | Reserved | — | Reserved; preserve the reset value. |
| 6:0 | `WRP1B_STRT` | rw | WRP area B start offset.<br>This bitfield contains the offset of the first page of the WRP area B. The number of effective bits depends on the size of the flash memory in the device. |

### FLASH_PCROP1BSR

Offset: `0x034`. Reset: `0b0000 0000 0000 0000 0000 000X XXXX XXXX`. [RM0490 ch 4.7.11](../../stm32c0-ref-manual.pdf#page=88).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:9 | Reserved | — | Reserved; preserve the reset value. |
| 8:0 | `PCROP1B_STRT` | rw | PCROP1B area start offset.<br>Contains the offset of the first subpage of the PCROP1B area. The number of effective bits depends on the size of the flash memory in the device. |

### FLASH_PCROP1BER

Offset: `0x038`. Reset: `0b0000 0000 0000 0000 0000 000X XXXX XXXX`. [RM0490 ch 4.7.12](../../stm32c0-ref-manual.pdf#page=88).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:9 | Reserved | — | Reserved; preserve the reset value. |
| 8:0 | `PCROP1B_END` | rw | PCROP1B area end offset.<br>Contains the offset of the last subpage of the PCROP1B area. The number of effective bits depends on the size of the flash memory in the device. |

### FLASH_SECR

Offset: `0x080`. Reset: `0b0000 0000 0000 000X 0000 0000 0XXX XXXX`. [RM0490 ch 4.7.13](../../stm32c0-ref-manual.pdf#page=89).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:17 | Reserved | — | Reserved; preserve the reset value. |
| 16 | `BOOT_LOCK` | rw | Used to force boot from user area.<br>`0`: Boot based on the pad/option bit configuration<br>`1`: Boot forced from main flash memory Caution: If the bit is set in association with RDP level 1, the debug capabilities of the device are disabled and the reset value of the DBG_SWEN bit of the FLASH_ACR register becomes zero. In this case, re-enabling of debug capabilities is possible only by setting the DBG_SWEN bit by the application code. |
| 15:7 | Reserved | — | Reserved; preserve the reset value. |
| 6:0 | `SEC_SIZE` | rw | Securable memory area size.<br>Contains the number of securable flash memory pages. The number of effective bits depends on the size of the flash memory in the device. |

[Reference index](../README.md)
