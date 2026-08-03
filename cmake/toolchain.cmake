# Cross-compilation toolchain file for arm-none-eabi (bare-metal ARM).
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(CMAKE_C_COMPILER arm-none-eabi-gcc)

# Without a linker script/startup the cmake internal test would fail -> skip it.
set(CMAKE_C_COMPILER_WORKS TRUE)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
set(CMAKE_ASM_COMPILER_WORKS TRUE)

# Build a static library for CMake's internal try_compile tests instead of an executable.
# This avoids needing a linker script or startup code during compiler feature detection.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Do not link against libc.
set(CMAKE_EXE_LINKER_FLAGS_INIT "-nostdlib")
