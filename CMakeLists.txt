cmake_minimum_required(VERSION 3.20)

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

if(ENABLE_CPPCHECK AND CPPCHECK_BIN)
    message(STATUS "Deep Cppcheck enabled: ${CPPCHECK_BIN}")
    set(CMAKE_C_CPPCHECK
        ${CPPCHECK_BIN}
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
        --quiet
    )
endif()

if(CPPCHECK_BIN)
    add_custom_target(cppcheck
        COMMAND ${CPPCHECK_BIN}
            --project=${CMAKE_BINARY_DIR}/compile_commands.json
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
            --bootloader-bin $<TARGET_FILE_DIR:bootloader>/bootloader.bin
            --bootloader-hex $<TARGET_FILE_DIR:bootloader>/bootloader.hex
            --bootloader-packaged $<TARGET_FILE_DIR:bootloader>/bootloader_packaged.bin
            --fw-bin $<TARGET_FILE_DIR:stub_fw>/stub_fw_packaged.bin
            --fw-hex $<TARGET_FILE_DIR:stub_fw>/stub_fw.hex
            --bootloader-map ${CMAKE_BINARY_DIR}/bootloader.map
            --fw-map ${CMAKE_BINARY_DIR}/stub_fw.map
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
