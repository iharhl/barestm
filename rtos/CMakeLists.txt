# ------------------------------------------------------------------------------
# barestm::rtos_preempt - optional preemptive kernel (opt-in)
#
# Do not link with barestm::malloc. Do not auto-link into firmware targets.
# ------------------------------------------------------------------------------

add_library(barestm_rtos_preempt INTERFACE)
add_library(barestm::rtos_preempt ALIAS barestm_rtos_preempt)

target_sources(barestm_rtos_preempt INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_sched.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_task.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_sem.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_mutex.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_miss.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_port.c
)
target_include_directories(barestm_rtos_preempt INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../core
    ${STM32_DEVICE_DIR}
)
target_link_libraries(barestm_rtos_preempt INTERFACE barestm::compile_options)
target_compile_definitions(barestm_rtos_preempt INTERFACE
    BAREST_HAS_RTOS=1
    RTOS_TASK_MAX=16
    RTOS_TICK_HZ=1000
)
