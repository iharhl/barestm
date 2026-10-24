# ------------------------------------------------------------------------------
# bootloader - verify + jump, with optional UART IAP and debug logging
#
# Set the options below before FetchContent / add_subdirectory of the package.
# ------------------------------------------------------------------------------

set(BL_DEBUG_LOG "none" CACHE STRING
    "Bootloader debug log: none|usart|rtt")
set_property(CACHE BL_DEBUG_LOG PROPERTY STRINGS none usart rtt)
option(BL_IAP_ENABLED
       "Enable UART in-application firmware update" OFF)

# Only supports Cortex-M0+ for now
if(NOT STM32_CPU STREQUAL "cortex-m0plus")
    message(FATAL_ERROR
        "The bootloader has no FPU/BASEPRI/MPU handoff for "
        "STM32_CPU=${STM32_CPU}.")
endif()

add_executable(bootloader
    main.c
    fw_verify.c
    fw_jump.c
    ${STM32_ARCH_DIR}/enter_image.S
)
if(BL_IAP_ENABLED)
    target_sources(bootloader PRIVATE fw_iap.c)
endif()

target_link_libraries(bootloader PRIVATE
    barestm::startup
    barestm::drivers
    barestm::log
)
if(BL_DEBUG_LOG STREQUAL "usart")
    target_link_libraries(bootloader PRIVATE barestm::log_usart)
elseif(BL_DEBUG_LOG STREQUAL "rtt")
    target_link_libraries(bootloader PRIVATE barestm::log_rtt)
elseif(NOT BL_DEBUG_LOG STREQUAL "none")
    message(FATAL_ERROR
        "BL_DEBUG_LOG must be one of none|usart|rtt "
        "(got: ${BL_DEBUG_LOG}).")
endif()
target_include_directories(bootloader PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(bootloader PRIVATE
    $<$<BOOL:${BL_IAP_ENABLED}>:BL_IAP_ENABLED>
)

barestm_target_image(bootloader
    LINKER_SCRIPT ${STM32_DEVICE_LINKER_DIR}/bootloader.ld
    PAD_TO ${STM32_BL_SIZE}
    DISASM
    SIZE_REPORT ${STM32_BL_SIZE}
)
