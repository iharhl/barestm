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
# It is a static library, so it needs its own LTO setting to match the
# Release images (as in cmake/target.cmake).
set_property(TARGET barestm_drivers PROPERTY
    INTERPROCEDURAL_OPTIMIZATION_RELEASE ${BARESTM_LTO})
add_library(barestm::drivers ALIAS barestm_drivers)
