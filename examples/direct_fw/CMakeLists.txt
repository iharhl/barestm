# ------------------------------------------------------------------------------
# Example: direct-reset firmware (no bootloader, full flash)
#
# Standalone consumer of barestm::firmware_direct.
# ------------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.20)
project(direct_fw_example C ASM)

# For a copied example, point this at your barestm checkout/submodule.
set(BARESTM_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." CACHE PATH
    "barestm source checkout")

# Alternative: FetchContent_Declare()/FetchContent_MakeAvailable() can add
# barestm from a checkout or Git repository. See docs/consume.md.
add_subdirectory("${BARESTM_SOURCE_DIR}" barestm)

add_executable(direct_fw main.c)

target_link_libraries(direct_fw PRIVATE
    barestm::firmware_direct
)

barestm_target_image(direct_fw)
