cmake_minimum_required(VERSION 3.20)

# ------------------------------------------------------------------------------
# Host-side unit tests for the bootloader.
#
# Built via the root host-tests preset (HOST_TESTS=ON), not the ARM tree:
#     cmake --preset host-tests && cmake --build --preset host-tests
#     ctest --preset host-tests
#
# Target presets cross-compile with cmake/toolchain.cmake; these runners use
# the host compiler.
# ------------------------------------------------------------------------------
# Keep executables at build/host-tests/ (not build/host-tests/tests/) so
# ctest and CMake Tools see them at a stable path under the host-tests preset.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}")

# Default to a Debug build
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# ------------------------------------------------------------------------------
# Unity test framework.
# Fetched automatically at configure time.
# ------------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(
    unity
    GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
    GIT_TAG        v2.6.0
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(unity)

set(PROJECT_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(CORE_DIR ${PROJECT_ROOT}/core)
set(DRIVERS_DIR ${PROJECT_ROOT}/drivers)
set(LOG_DIR ${PROJECT_ROOT}/services/log)
set(MALLOC_DIR ${PROJECT_ROOT}/services/malloc)
set(DEVICE_DIR ${PROJECT_ROOT}/device/stm32c011xx)
set(ARCH_DIR ${PROJECT_ROOT}/device/arch/armv6m)
set(STUBS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/unit/stubs)
set(HELPERS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/unit/helpers)
set(TEST_WARNINGS -Wall -Wextra -Wpedantic)
set(TEST_SANITIZERS -fsanitize=address,undefined -fno-omit-frame-pointer)

enable_testing()

# ------------------------------------------------------------------------------
# barestm_unit_test(<name> [SOURCES ...] [INCLUDES ...] [DEFINES ...])
#
# Builds <name>_test from unit/<name>_test.c plus SOURCES, with warnings,
# sanitizers and Unity, and registers it as ctest <name>. INCLUDES keep
# their order, so stubs listed first shadow the target headers.
# ------------------------------------------------------------------------------
function(barestm_unit_test name)
    cmake_parse_arguments(ARG "" "" "SOURCES;INCLUDES;DEFINES" ${ARGN})
    if(ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR
            "barestm_unit_test(${name}): unknown arguments: ${ARG_UNPARSED_ARGUMENTS}")
    endif()

    set(_exe ${name}_test)
    add_executable(${_exe} unit/${name}_test.c ${ARG_SOURCES})
    target_include_directories(${_exe} PRIVATE ${ARG_INCLUDES})
    target_compile_definitions(${_exe} PRIVATE ${ARG_DEFINES})
    target_compile_options(${_exe} PRIVATE ${TEST_WARNINGS} ${TEST_SANITIZERS})
    target_link_options(${_exe} PRIVATE ${TEST_SANITIZERS})
    target_link_libraries(${_exe} PRIVATE unity)
    add_test(NAME ${name} COMMAND ${_exe})
endfunction()

# ------------------------------------------------------------------------------
# Unit tests
# ------------------------------------------------------------------------------

# Firmware image verification.
barestm_unit_test(verify
    SOURCES  ${HELPERS_DIR}/crc_reference.c ${HELPERS_DIR}/fw_image.c
    INCLUDES ${STUBS_DIR} ${PROJECT_ROOT}/bootloader ${DRIVERS_DIR} ${CORE_DIR}
             ${LOG_DIR} ${DEVICE_DIR} ${ARCH_DIR} ${HELPERS_DIR}
)

# Flash driver.
barestm_unit_test(flash
    INCLUDES ${STUBS_DIR} ${DRIVERS_DIR} ${CORE_DIR} ${DEVICE_DIR} ${ARCH_DIR}
)

# RCC LSE start/stop.
barestm_unit_test(rcc_lse
    INCLUDES ${STUBS_DIR} ${DRIVERS_DIR} ${CORE_DIR} ${DEVICE_DIR} ${ARCH_DIR}
)

# IWDG / WWDG drivers.
barestm_unit_test(watchdog
    INCLUDES ${STUBS_DIR} ${DRIVERS_DIR} ${CORE_DIR} ${DEVICE_DIR} ${ARCH_DIR}
)

# UART IAP protocol.
barestm_unit_test(iap
    SOURCES  ${HELPERS_DIR}/crc_reference.c ${HELPERS_DIR}/fw_image.c
             ${HELPERS_DIR}/iap_host.c ${HELPERS_DIR}/usart_host.c
    INCLUDES ${STUBS_DIR} ${PROJECT_ROOT}/bootloader ${DRIVERS_DIR} ${CORE_DIR}
             ${LOG_DIR} ${DEVICE_DIR} ${ARCH_DIR} ${HELPERS_DIR}
)

# Crash dump capture.
barestm_unit_test(crash_dump
    SOURCES  ${HELPERS_DIR}/crash_time_host.c
    INCLUDES ${STUBS_DIR} ${CORE_DIR} ${DEVICE_DIR} ${ARCH_DIR}
)

# Boot data (reset cause, IAP request).
barestm_unit_test(bootdata
    INCLUDES ${STUBS_DIR} ${CORE_DIR} ${DEVICE_DIR} ${ARCH_DIR}
)

# Crash dump report over UART.
barestm_unit_test(crash_dump_uart
    SOURCES  ${HELPERS_DIR}/usart_host.c ${CORE_DIR}/crash_dump_uart.c
    INCLUDES ${CORE_DIR} ${DEVICE_DIR} ${DRIVERS_DIR} ${HELPERS_DIR}
    DEFINES  CRASH_DUMP_UART_ENABLED CRASH_DUMP_UART_POLL_LIMIT=32U
)

# CRC known-answer contract: crc_reference.c must match crc_known_answers.h
# (same pairs as tools/crc.py in integration/test_crc_contract.py).
barestm_unit_test(crc_contract
    SOURCES  ${HELPERS_DIR}/crc_reference.c
    INCLUDES ${HELPERS_DIR} ${DRIVERS_DIR}
)

# Heap allocator.
barestm_unit_test(malloc
    INCLUDES ${STUBS_DIR} ${MALLOC_DIR} ${CORE_DIR}
)

# Preemptive RTOS scheduler.
barestm_unit_test(rtos
    INCLUDES ${STUBS_DIR} ${HELPERS_DIR} ${PROJECT_ROOT}/rtos/include ${PROJECT_ROOT}/rtos ${CORE_DIR} ${DEVICE_DIR} ${ARCH_DIR}
    DEFINES  RTOS_ENABLED RTOS_TICK_HZ=1000U RTOS_WDG_ENABLED
)

# Scheduler invariants under random legal event interleavings.
barestm_unit_test(rtos_fuzz
    INCLUDES ${STUBS_DIR} ${PROJECT_ROOT}/rtos/include ${PROJECT_ROOT}/rtos ${CORE_DIR} ${DEVICE_DIR} ${ARCH_DIR}
    DEFINES  RTOS_ENABLED RTOS_TICK_HZ=1000U
)

# SEGGER RTT log backend.
include(${PROJECT_ROOT}/cmake/segger_rtt.cmake)
barestm_unit_test(log_rtt
    SOURCES  ${LOG_DIR}/log_rtt.c ${SEGGER_RTT_SOURCE_DIR}/RTT/SEGGER_RTT.c
    INCLUDES ${STUBS_DIR} ${LOG_DIR} ${SEGGER_RTT_SOURCE_DIR}/RTT
    DEFINES  LOG_RTT_ENABLED RTT_BUFFER_SIZE=${RTT_BUFFER_SIZE} RTT_UP_BUFFERS=2
)
