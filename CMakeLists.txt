cmake_minimum_required(VERSION 2.8)

project(NelsonModel)

set(CMAKE_CXX_STANDARD 11)

# Find all CPP files in the src directory
file(GLOB CPP_FILES *.cpp)

# Add the CPP files to the executable
add_executable(test_nelson_model ${CPP_FILES})
