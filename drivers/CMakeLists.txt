add_library(barestm_drivers STATIC
    crc.c
    rcc.c
    usart.c
    flash.c
    iwdg.c
    wwdg.c
)

# Public so linkers of barestm_drivers see driver headers and the device pack.
target_include_directories(barestm_drivers PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../core
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(barestm_drivers PUBLIC barestm::device)
add_library(barestm::drivers ALIAS barestm_drivers)
