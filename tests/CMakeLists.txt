cmake_minimum_required(VERSION 3.20)

# ------------------------------------------------------------------------------
# Host-side unit tests for the bootloader.
#
# Built via the root host-tests preset (HOST_TESTS=ON), not the ARM tree:
#     cmake --preset host-tests && cmake --build --preset host-tests
#     ctest --preset host-tests
#
# Firmware presets cross-compile with cmake/toolchain.cmake; these runners use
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
set(LOG_DIR ${PROJECT_ROOT}/services/log)
set(MALLOC_DIR ${PROJECT_ROOT}/services/malloc)
set(DEVICE_DIR ${PROJECT_ROOT}/device/stm32c011xx)
set(ARCH_DIR ${PROJECT_ROOT}/device/arch/armv6m)
set(TEST_WARNINGS -Wall -Wextra -Wpedantic)
set(TEST_SANITIZERS -fsanitize=address,undefined -fno-omit-frame-pointer)

add_compile_definitions(HOST_TESTS=1)

enable_testing()

# ------------------------------------------------------------------------------
# Compile test (and stubbed production) sources for the host.
# ------------------------------------------------------------------------------
add_executable(verify_test
    unit/verify_test.c
    unit/helpers/crc_reference.c
    unit/helpers/fw_image.c
)
target_include_directories(verify_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/unit/stubs
    ${PROJECT_ROOT}/bootloader
    ${PROJECT_ROOT}/drivers
    ${CORE_DIR}
    ${LOG_DIR}
    ${DEVICE_DIR}
    ${ARCH_DIR}
    unit/helpers
)
target_compile_options(verify_test PRIVATE ${TEST_WARNINGS} ${TEST_SANITIZERS})
target_link_options(verify_test PRIVATE ${TEST_SANITIZERS})
target_link_libraries(verify_test PRIVATE unity)

add_test(NAME verify COMMAND verify_test)

# ------------------------------------------------------------------------------
# Flash driver tests.
# ------------------------------------------------------------------------------
add_executable(flash_test
    unit/flash_test.c
)
target_include_directories(flash_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/unit/stubs
    ${PROJECT_ROOT}/drivers
    ${CORE_DIR}
    ${DEVICE_DIR}
    ${ARCH_DIR}
)
target_compile_definitions(flash_test PRIVATE FLASH_HOST_TEST=1)
target_compile_options(flash_test PRIVATE ${TEST_WARNINGS} ${TEST_SANITIZERS})
target_link_options(flash_test PRIVATE ${TEST_SANITIZERS})
target_link_libraries(flash_test PRIVATE unity)

add_test(NAME flash COMMAND flash_test)

# ------------------------------------------------------------------------------
# Watchdog driver tests.
# ------------------------------------------------------------------------------
add_executable(watchdog_test
    unit/watchdog_test.c
)
target_include_directories(watchdog_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/unit/stubs
    ${PROJECT_ROOT}/drivers
    ${CORE_DIR}
    ${DEVICE_DIR}
    ${ARCH_DIR}
)
target_compile_options(watchdog_test PRIVATE ${TEST_WARNINGS} ${TEST_SANITIZERS})
target_link_options(watchdog_test PRIVATE ${TEST_SANITIZERS})
target_link_libraries(watchdog_test PRIVATE unity)

add_test(NAME watchdog COMMAND watchdog_test)

# ------------------------------------------------------------------------------
# UART IAP protocol tests.
# ------------------------------------------------------------------------------
add_executable(iap_test
    unit/iap_test.c
    unit/helpers/crc_reference.c
    unit/helpers/fw_image.c
    unit/helpers/iap_host.c
    unit/helpers/usart_host.c
)
target_include_directories(iap_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/unit/stubs
    ${PROJECT_ROOT}/bootloader
    ${PROJECT_ROOT}/drivers
    ${CORE_DIR}
    ${LOG_DIR}
    ${DEVICE_DIR}
    ${ARCH_DIR}
    unit/helpers
)
target_compile_options(iap_test PRIVATE ${TEST_WARNINGS} ${TEST_SANITIZERS})
target_link_options(iap_test PRIVATE ${TEST_SANITIZERS})
target_link_libraries(iap_test PRIVATE unity)

add_test(NAME iap COMMAND iap_test)

# ------------------------------------------------------------------------------
# Crash-dump tests.
# ------------------------------------------------------------------------------
add_executable(crash_dump_test
    unit/crash_dump_test.c
)
target_include_directories(crash_dump_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/unit/stubs
    ${CORE_DIR}
    ${DEVICE_DIR}
    ${ARCH_DIR}
)
target_compile_options(crash_dump_test PRIVATE ${TEST_WARNINGS} ${TEST_SANITIZERS})
target_link_options(crash_dump_test PRIVATE ${TEST_SANITIZERS})
target_link_libraries(crash_dump_test PRIVATE unity)

add_test(NAME crash_dump COMMAND crash_dump_test)

# ------------------------------------------------------------------------------
# Boot-data tests (reset cause, IAP request).
# ------------------------------------------------------------------------------
add_executable(bootdata_test
    unit/bootdata_test.c
)
target_include_directories(bootdata_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/unit/stubs
    ${CORE_DIR}
    ${DEVICE_DIR}
    ${ARCH_DIR}
)
target_compile_options(bootdata_test PRIVATE ${TEST_WARNINGS} ${TEST_SANITIZERS})
target_link_options(bootdata_test PRIVATE ${TEST_SANITIZERS})
target_link_libraries(bootdata_test PRIVATE unity)

add_test(NAME bootdata COMMAND bootdata_test)

# ------------------------------------------------------------------------------
# Crash-dump via UART tests.
# ------------------------------------------------------------------------------
add_executable(crash_dump_uart_test
    unit/crash_dump_uart_test.c
    unit/helpers/usart_host.c
    ${CORE_DIR}/crash_dump_uart.c
)
target_include_directories(crash_dump_uart_test PRIVATE
    ${CORE_DIR}
    ${DEVICE_DIR}
    ${PROJECT_ROOT}/drivers
    unit/helpers
)
target_compile_definitions(crash_dump_uart_test PRIVATE
    CRASH_DUMP_UART_ENABLED
    CRASH_DUMP_UART_POLL_LIMIT=32U
)
target_compile_options(crash_dump_uart_test PRIVATE ${TEST_WARNINGS} ${TEST_SANITIZERS})
target_link_options(crash_dump_uart_test PRIVATE ${TEST_SANITIZERS})
target_link_libraries(crash_dump_uart_test PRIVATE unity)

add_test(NAME crash_dump_uart COMMAND crash_dump_uart_test)

# ------------------------------------------------------------------------------
# CRC known-answer contract: crc_reference.c must match helpers/crc_known_answers.h
# (same pairs as helpers/crc_known_answers.py vs tools/crc.py in pytest).
# ------------------------------------------------------------------------------
add_executable(crc_contract_test
    unit/crc_contract_test.c
    unit/helpers/crc_reference.c
)
target_include_directories(crc_contract_test PRIVATE
    unit/helpers
    ${CMAKE_CURRENT_SOURCE_DIR}/helpers
    ${PROJECT_ROOT}/drivers
)
target_compile_options(crc_contract_test PRIVATE ${TEST_WARNINGS} ${TEST_SANITIZERS})
target_link_options(crc_contract_test PRIVATE ${TEST_SANITIZERS})
target_link_libraries(crc_contract_test PRIVATE unity)

add_test(NAME crc_contract COMMAND crc_contract_test)

# ------------------------------------------------------------------------------
# Heap allocator tests.
# ------------------------------------------------------------------------------
add_executable(malloc_test
    unit/malloc_test.c
)
target_include_directories(malloc_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/unit/stubs
    ${MALLOC_DIR}
    ${CORE_DIR}
)
target_compile_definitions(malloc_test PRIVATE MALLOC_HOST_TEST)
target_compile_options(malloc_test PRIVATE
    ${TEST_WARNINGS}
    ${TEST_SANITIZERS}
    # Our API uses uint32_t sizes; disable libc builtins that expect size_t.
    -fno-builtin-malloc
    -fno-builtin-calloc
    -fno-builtin-realloc
    -fno-builtin-free
)
target_link_options(malloc_test PRIVATE ${TEST_SANITIZERS})
target_link_libraries(malloc_test PRIVATE unity)

add_test(NAME malloc COMMAND malloc_test)

# ------------------------------------------------------------------------------
# Preemptive RTOS scheduler tests (portable core, stubbed ARM port).
# ------------------------------------------------------------------------------
add_executable(rtos_test
    unit/rtos_test.c
)
target_include_directories(rtos_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/unit/stubs
    ${PROJECT_ROOT}/rtos
    ${CORE_DIR}
    ${DEVICE_DIR}
    ${ARCH_DIR}
)
target_compile_definitions(rtos_test PRIVATE
    RTOS_HOST_TEST
    RTOS_ENABLED
    RTOS_TICK_HZ=1000U
    RTOS_WDG_ENABLED
)
target_compile_options(rtos_test PRIVATE ${TEST_WARNINGS} ${TEST_SANITIZERS})
target_link_options(rtos_test PRIVATE ${TEST_SANITIZERS})
target_link_libraries(rtos_test PRIVATE unity)

add_test(NAME rtos COMMAND rtos_test)

# ------------------------------------------------------------------------------
# SEGGER RTT log backend tests.
# ------------------------------------------------------------------------------
include(${PROJECT_ROOT}/cmake/segger_rtt.cmake)

add_executable(log_rtt_test
    unit/log_rtt_test.c
    ${LOG_DIR}/log_rtt.c
    ${SEGGER_RTT_SOURCE_DIR}/RTT/SEGGER_RTT.c
)
target_include_directories(log_rtt_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/unit/stubs
    ${LOG_DIR}
    ${SEGGER_RTT_SOURCE_DIR}/RTT
)
target_compile_options(log_rtt_test PRIVATE ${TEST_WARNINGS} ${TEST_SANITIZERS})
target_link_options(log_rtt_test PRIVATE ${TEST_SANITIZERS})
target_link_libraries(log_rtt_test PRIVATE unity)
target_compile_definitions(log_rtt_test PRIVATE
    LOG_RTT_ENABLED
    RTT_BUFFER_SIZE=${RTT_BUFFER_SIZE}
)

add_test(NAME log_rtt COMMAND log_rtt_test)
