# ------------------------------------------------------------------------------
# stm32c011::compile_options - shared compile options
#
# Including this file creates the INTERFACE library immediately. Link it from
# any target that should inherit the MCU options (ll_drivers, stm32c011::startup).
#
# Cache variable DEBUG_OPTIMIZATION selects -Og (default) or -O0 for
# Debug builds; presets set it (see CMakePresets.json).
# ------------------------------------------------------------------------------

set(DEBUG_OPTIMIZATION "-Og" CACHE STRING
    "Debug-build optimization flag (-Og default, or -O0 for statement stepping)")
set_property(CACHE DEBUG_OPTIMIZATION PROPERTY STRINGS -Og -O0)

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
    $<$<CONFIG:Debug>:-g ${DEBUG_OPTIMIZATION} -DDEBUG>
    $<$<CONFIG:Release>:-Os -DRELEASE>
)
