# ------------------------------------------------------------------------------
# stm32c011::compile_options - shared compile options
#
# Including this file creates the INTERFACE library immediately. Link it from
# any target that should inherit the MCU options (stm32c011::drivers,
# stm32c011::startup, stm32c011::malloc, and package consumers).
#
# Debug/Release optimization and -DDEBUG/-DRELEASE come from cmake/toolchain.cmake
# ------------------------------------------------------------------------------

add_library(stm32c011_compile_options INTERFACE)
add_library(stm32c011::compile_options ALIAS stm32c011_compile_options)

target_compile_features(stm32c011_compile_options INTERFACE c_std_11)

target_compile_options(stm32c011_compile_options INTERFACE
    -mcpu=cortex-m0plus
    -mthumb
    -ffreestanding
    -ffunction-sections
    -fdata-sections
    -Wall
    -Wextra
    -Wpedantic
)
