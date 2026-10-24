# ------------------------------------------------------------------------------
# Example: independent and window watchdogs on direct-reset firmware
#
# Builds separate IWDG and WWDG images using barestm::drivers.
# ------------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.20)
project(watchdog_example C ASM)

# For a copied example, point this at your barestm checkout/submodule.
set(BARESTM_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." CACHE PATH
    "barestm source checkout")

# Alternative: FetchContent_Declare()/FetchContent_MakeAvailable() can add
# barestm from a checkout or Git repository. See docs/consume.md.
add_subdirectory("${BARESTM_SOURCE_DIR}" barestm)

add_executable(iwdg_fw iwdg_main.c)

target_link_libraries(iwdg_fw PRIVATE
    barestm::firmware_direct
    barestm::drivers
)

barestm_target_image(iwdg_fw)

add_executable(wwdg_fw wwdg_main.c)

target_link_libraries(wwdg_fw PRIVATE
    barestm::firmware_direct
    barestm::drivers
)

barestm_target_image(wwdg_fw)
