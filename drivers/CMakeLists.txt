add_library(ll_drivers STATIC
    crc.c
    rcc.c
)

target_include_directories(ll_drivers PUBLIC
    ${CMAKE_SOURCE_DIR}/common
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_options(ll_drivers PRIVATE
    -mcpu=cortex-m0plus
    -mthumb
    -ffunction-sections
    -fdata-sections
    -Wall
    -Wextra
    -Wpedantic
    -std=c99
    $<$<CONFIG:Debug>:-g>
    $<$<CONFIG:Debug>:-O0>
    $<$<CONFIG:Release>:-Os -DRELEASE>
)
