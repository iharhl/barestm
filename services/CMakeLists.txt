# ------------------------------------------------------------------------------
# Opt-in application services:
#   barestm::log       - log.h; LOG_* compile to nothing without a backend
#   barestm::log_usart - LOG_* over the USART1 console
#   barestm::log_rtt   - LOG_* over SEGGER RTT channel 0
#   barestm::malloc    - lightweight allocator
# ------------------------------------------------------------------------------

# ------------------------------------------------------------------------------
# barestm::log - log.h only, no backend
# ------------------------------------------------------------------------------
add_library(barestm_log INTERFACE)
add_library(barestm::log ALIAS barestm_log)
target_include_directories(barestm_log INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/log)

# ------------------------------------------------------------------------------
# barestm::log_usart - debug logging over USART1 (bootloader or firmware)
# ------------------------------------------------------------------------------
# The LOG_* macros write to the console that the image's main() starts.
add_library(barestm_log_usart INTERFACE)
add_library(barestm::log_usart ALIAS barestm_log_usart)

target_link_libraries(barestm_log_usart INTERFACE
    barestm::log
    barestm::drivers
)
target_compile_definitions(barestm_log_usart INTERFACE
    LOG_USART_ENABLED
)

# ------------------------------------------------------------------------------
# barestm::log_rtt - debug logging over SEGGER RTT (bootloader or firmware)
# ------------------------------------------------------------------------------
# The SEGGER RTT sources are fetched at configure time via FetchContent; a first
# configure needs network. log/SEGGER_RTT_Conf.h configures them.
include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/segger_rtt.cmake)

add_library(barestm_log_rtt INTERFACE)
add_library(barestm::log_rtt ALIAS barestm_log_rtt)

target_sources(barestm_log_rtt INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/log/log_rtt.c
    ${SEGGER_RTT_SOURCE_DIR}/RTT/SEGGER_RTT.c
)
target_include_directories(barestm_log_rtt INTERFACE
    ${SEGGER_RTT_SOURCE_DIR}/RTT
)
target_link_libraries(barestm_log_rtt INTERFACE
    barestm::log
    barestm::compile_options
)
target_compile_definitions(barestm_log_rtt INTERFACE
    LOG_RTT_ENABLED
    RTT_BUFFER_SIZE=${RTT_BUFFER_SIZE}
    RTT_UP_BUFFERS=${RTT_UP_BUFFERS}
)

# ------------------------------------------------------------------------------
# barestm::malloc - lightweight allocator
# ------------------------------------------------------------------------------
add_library(barestm_malloc INTERFACE)
add_library(barestm::malloc ALIAS barestm_malloc)

target_sources(barestm_malloc INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/malloc/malloc.c
)
target_include_directories(barestm_malloc INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/malloc
    ${CMAKE_CURRENT_SOURCE_DIR}/../core
)
target_link_libraries(barestm_malloc INTERFACE barestm::device)
target_compile_definitions(barestm_malloc INTERFACE MALLOC_ENABLED)
