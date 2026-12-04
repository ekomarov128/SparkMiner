# Host-side CPU benchmarks for SparkMiner, run with CodSpeed.
#
# These build the portable mining code (software SHA-256) for the host
# machine. The ESP32 hardware and assembly SHA paths cannot run off-device.
#
#   cmake -S bench -B bench/build -DCODSPEED_MODE=simulation
#   cmake --build bench/build -j
#   codspeed run -m simulation -- ./bench/build/sparkminer_bench

cmake_minimum_required(VERSION 3.14)
include(FetchContent)

project(sparkminer_bench LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Release optimizations with debug info, so CodSpeed flame graphs show symbols.
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

set(BENCHMARK_DOWNLOAD_DEPENDENCIES ON)
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    google_benchmark
    GIT_REPOSITORY https://github.com/CodSpeedHQ/codspeed-cpp
    GIT_TAG v3.0.1
    SOURCE_SUBDIR google_benchmark
)
FetchContent_MakeAvailable(google_benchmark)

set(SPARKMINER_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../src)

add_executable(sparkminer_bench
    bench_sha256.cpp
    ${SPARKMINER_SRC}/mining/miner_sha256.cpp
)

target_include_directories(sparkminer_bench PRIVATE
    # Host stand-ins for the Arduino/ESP-IDF headers the mining code includes
    ${CMAKE_CURRENT_SOURCE_DIR}/stubs
    ${SPARKMINER_SRC}/mining
)

# Match the firmware's optimization level (-O3 -funroll-loops in platformio.ini)
target_compile_options(sparkminer_bench PRIVATE -O3 -funroll-loops)

target_link_libraries(sparkminer_bench benchmark::benchmark)
