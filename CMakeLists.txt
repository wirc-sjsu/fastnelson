cmake_minimum_required(VERSION 3.10)

project(
    NFDRS
    VERSION 1.0.0
    LANGUAGES CXX CUDA
)

set(CMAKE_BUILD_TYPE Release)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set the third_party and utils directory
set(THIRD_PARTY_DIR "${CMAKE_SOURCE_DIR}/third_party")
set(UTILS_DIR "${CMAKE_SOURCE_DIR}/utils")

# Compiler flags for GPU (A100 or GH200)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -stdpar -acc -Minfo=accel")

add_subdirectory(Calc)
add_subdirectory(LFM)
add_subdirectory(DFM)
add_subdirectory(utils)