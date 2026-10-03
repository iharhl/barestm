add_library(ll_drivers STATIC
    crc.c
    rcc.c
    usart.c
    flash.c
    iwdg.c
    wwdg.c
)

# Public so linkers of ll_drivers see driver headers and the device pack.
target_include_directories(ll_drivers PUBLIC
    ${STM32_DEVICE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../core
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(ll_drivers PUBLIC barestm::compile_options)
add_library(barestm::drivers ALIAS ll_drivers)
