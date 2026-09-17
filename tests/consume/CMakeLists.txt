cmake_minimum_required(VERSION 3.20)

# Nested consumer of the package (CMAKE_SOURCE_DIR is this directory, so
# the package takes the FetchContent / add_subdirectory early-return).
# From the repo root:
#   cmake -S tests/consume -B build/consume -G Ninja \
#     -DCMAKE_TOOLCHAIN_FILE=<repo>/cmake/toolchain.cmake \
#     -DCMAKE_BUILD_TYPE=Release -DBARESTM_LOG_RTT=ON
#   cmake --build build/consume

project(barestm_consume_smoke C ASM)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../.. ${CMAKE_CURRENT_BINARY_DIR}/barestm)

add_executable(consume_fw main.c)
target_link_libraries(consume_fw PRIVATE barestm::firmware_direct)
if(BARESTM_LOG_RTT)
    target_link_libraries(consume_fw PRIVATE barestm::log_rtt)
endif()
barestm_target_image(consume_fw)
