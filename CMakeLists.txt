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

add_subdirectory(DFM)
