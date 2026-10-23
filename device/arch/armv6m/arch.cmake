# ------------------------------------------------------------------------------
# ARMv6-M (Cortex-M0/M0+) architecture layer
#
# Included by the device pack (device.cmake) of every part with this core.
# Holds everything that depends on the CPU core rather than the chip.
# ------------------------------------------------------------------------------

set(STM32_ARCH_DIR "${CMAKE_CURRENT_LIST_DIR}" CACHE INTERNAL
    "CPU-core layer of the selected device pack")
