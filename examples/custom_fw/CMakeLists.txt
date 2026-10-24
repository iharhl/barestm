# ------------------------------------------------------------------------------
# Example: barestm::startup + barestm::log_usart + custom linker script
#
# Standalone consumer with its own MEMORY map and USART logging.
# ------------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.20)
project(custom_fw_example C ASM)

# For a copied example, point this at your barestm checkout/submodule.
set(BARESTM_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." CACHE PATH
    "barestm source checkout")

# Alternative: FetchContent_Declare()/FetchContent_MakeAvailable() can add
# barestm from a checkout or Git repository. See docs/consume.md.
add_subdirectory("${BARESTM_SOURCE_DIR}" barestm)

add_executable(custom_fw main.c)

target_link_libraries(custom_fw PRIVATE
    barestm::startup
    barestm::log_usart
)

barestm_target_image(custom_fw
    LINKER_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/linker.ld"
)
