cmake_minimum_required(VERSION 3.20)

# Host Unity tests from the repo root: cmake --preset host-tests
# (sets HOST_TESTS=ON). Single supported entry point so workflows work.
option(HOST_TESTS
       "Configure host Unity unit tests instead of the ARM firmware tree" OFF)
if(HOST_TESTS)
    project(stm32-baremetal-host-tests C)
    enable_testing()
    add_subdirectory(tests)
    return()
endif()

project(stm32-baremetal C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Always export compile_commands.json for clangd and static analysis tools
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# If this repo is pulled via FetchContent / add_subdirectory, consumers only gets
# the reusable package targets without the analyzers, uv-dependent tests, etc.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(STM32_BAREMETAL_IS_TOP_LEVEL TRUE)
else()
    set(STM32_BAREMETAL_IS_TOP_LEVEL FALSE)
endif()

# ------------------------------------------------------------------------------
# Reusable package targets (always available to consumers)
# ------------------------------------------------------------------------------
# stm32c011::compile_options is created here (FetchContent consumers need it too).
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/stm32c011_compile_options.cmake)
# Defines add_flash_target()
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/add_flash_target.cmake)

add_subdirectory(drivers)
add_subdirectory(common)

if(NOT STM32_BAREMETAL_IS_TOP_LEVEL)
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
