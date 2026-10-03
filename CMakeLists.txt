cmake_minimum_required(VERSION 3.20)

# If this repo is pulled via FetchContent / add_subdirectory, consumers only
# get the reusable package targets without the analyzers, uv-dependent tests,
# etc.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(BARESTM_IS_TOP_LEVEL TRUE)
else()
    set(BARESTM_IS_TOP_LEVEL FALSE)
endif()

# Host Unity tests from the repo root: cmake --preset host-tests
# (sets HOST_TESTS=ON). Ignored when this tree is not top-level.
option(HOST_TESTS
       "Configure host Unity unit tests instead of the ARM firmware tree" OFF)
if(HOST_TESTS AND BARESTM_IS_TOP_LEVEL)
    project(barestm-host-tests C)
    enable_testing()
    add_subdirectory(tests)
    return()
endif()

project(barestm C ASM)

# Always export compile_commands.json for clangd and static analysis tools
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ------------------------------------------------------------------------------
# Device pack
# ------------------------------------------------------------------------------
set(STM32_DEVICE "stm32c011xx" CACHE STRING
    "Device pack directory under device/ (only stm32c011xx for now)")
set(_STM32_KNOWN_DEVICES stm32c011xx)
if(NOT STM32_DEVICE IN_LIST _STM32_KNOWN_DEVICES)
    list(JOIN _STM32_KNOWN_DEVICES ", " _STM32_KNOWN_DEVICES_STR)
    message(FATAL_ERROR
        "Unknown STM32_DEVICE=${STM32_DEVICE}. Known: ${_STM32_KNOWN_DEVICES_STR}")
endif()
include(${CMAKE_CURRENT_SOURCE_DIR}/device/${STM32_DEVICE}/device.cmake)

# Defines barestm_target_image() and barestm_add_bootloader()
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/target.cmake)

add_subdirectory(drivers)
add_subdirectory(core)
add_subdirectory(rtos)

# FetchContent / add_subdirectory: library-only unless the consumer opts in.
# This repo as CMake root always builds the bootloader.
if(NOT BARESTM_IS_TOP_LEVEL)
    option(BARESTM_BUILD_BOOTLOADER
           "Build the packaged bootloader executable" OFF)
    if(BARESTM_BUILD_BOOTLOADER)
        add_subdirectory(bootloader)
    endif()
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/jlink.cmake)
    return()
endif()

# ------------------------------------------------------------------------------
# Static Analysis: GCC Static Analyzer
# ------------------------------------------------------------------------------
option(ENABLE_GCC_ANALYZER "Enable GCC built-in static analyzer (-fanalyzer)" ON)

if(ENABLE_GCC_ANALYZER)
    include(CheckCCompilerFlag)
    check_c_compiler_flag("-fanalyzer" HAVE_FANALYZER)
    if(HAVE_FANALYZER)
        message(STATUS "GCC Static Analyzer (-fanalyzer) enabled")
        add_compile_options($<$<COMPILE_LANGUAGE:C>:-fanalyzer>)
    else()
        message(WARNING "-fanalyzer requested but not supported by current C compiler")
    endif()
endif()

# ------------------------------------------------------------------------------
# Static Analysis: Cppcheck
# ------------------------------------------------------------------------------
find_program(CPPCHECK_BIN cppcheck)
option(ENABLE_CPPCHECK "Enable Cppcheck static analysis during compilation" ON)

set(CPPCHECK_ARGS
    --enable=all
    --inconclusive
    --std=c11
    --check-level=exhaustive
    --inline-suppr
    --suppress=missingIncludeSystem
    --suppress=unusedFunction
    --suppress=staticFunction
    --suppress=unmatchedSuppression
    --suppress=checkersReport
)

# Suppress checks from fetched RTT folder
FetchContent_GetProperties(segger_rtt SOURCE_DIR _segger_rtt_source_dir)
if(_segger_rtt_source_dir)
    list(APPEND CPPCHECK_ARGS "--suppress=*:${_segger_rtt_source_dir}/*")
endif()

if(ENABLE_CPPCHECK AND CPPCHECK_BIN)
    message(STATUS "Deep Cppcheck enabled: ${CPPCHECK_BIN}")
    set(CMAKE_C_CPPCHECK
        ${CPPCHECK_BIN}
        ${CPPCHECK_ARGS}
        --quiet
    )
endif()

if(CPPCHECK_BIN)
    add_custom_target(cppcheck
        COMMAND ${CPPCHECK_BIN}
            --project=${CMAKE_BINARY_DIR}/compile_commands.json
            ${CPPCHECK_ARGS}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Running standalone deep Cppcheck analysis..."
    )
endif()

# ------------------------------------------------------------------------------
# In-tree applications
# ------------------------------------------------------------------------------
add_subdirectory(bootloader)
add_subdirectory(tests/stub_fw)
add_subdirectory(example/direct_fw)
add_subdirectory(example/custom_fw)
add_subdirectory(example/rtos_preempt)
add_subdirectory(example/watchdog)

# ------------------------------------------------------------------------------
# Integration tests (CTest): verify the built binary artifacts.
# The test suite lives in tests/integration and runs with pytest under the
# uv-managed environment (see pyproject.toml at the repository root).
# ------------------------------------------------------------------------------
find_program(UV uv)
if(NOT UV)
    message(FATAL_ERROR
        "uv is required to run the integration tests. Install it via "
        "`brew install uv` or https://docs.astral.sh/uv/getting-started/installation/")
endif()

enable_testing()
add_test(NAME integration_artifacts
    COMMAND ${UV} run --frozen --quiet --project ${CMAKE_SOURCE_DIR} pytest tests/integration
            --arm-build-dir ${CMAKE_BINARY_DIR}
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)


# Optional host targets (flash_all / erase / size) not part of the
# compile/link/test graph.
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/jlink.cmake)
