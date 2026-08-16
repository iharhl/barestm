#ifndef DEVICE_H
#define DEVICE_H

/*
 * STM32C011xx device pack: register map, layout, and vector-table size.
 * Core and drivers include this header instead of naming a part.
 */

#include "layout.h"
#include "stm32c011xx.h"

#define STM32_CORE_VECTOR_COUNT 16U
#define STM32_IRQ_COUNT         32U
#define STM32_VECTOR_COUNT      (STM32_CORE_VECTOR_COUNT + STM32_IRQ_COUNT)
#define STM32_VECTOR_TABLE_SIZE (STM32_VECTOR_COUNT * sizeof(uint32_t))

#endif /* DEVICE_H */
