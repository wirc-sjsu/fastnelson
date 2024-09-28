cmake_minimum_required(VERSION 3.10)

project(
    NelsonModel
    VERSION 1.0.0
    LANGUAGES CXX CUDA
)

set(CMAKE_BUILD_TYPE Release)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set the third_party directory
set(THIRD_PARTY_DIR "${CMAKE_SOURCE_DIR}/third_party")

# Compiler flags for GPU (A100 or GH200)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -stdpar -acc -Minfo=accel")

# Add the executable and source files
add_executable(test_nelson_model
    src/main.cpp
    src/deadfuelmoisture.cpp
    src/dfmcalcstate.cpp
)

# Include directories
target_include_directories(test_nelson_model PRIVATE
    ${CMAKE_SOURCE_DIR}/include          # Local include directory
    ${THIRD_PARTY_DIR}/include           # Include third_party include directory
)

# Link directories
target_link_directories(test_nelson_model PRIVATE
    ${THIRD_PARTY_DIR}/lib               # Link to third_party lib directory
)

# Link libraries
target_link_libraries(test_nelson_model PRIVATE
    netcdf_c++4                          # NetCDF C++ library
    netcdf                               # NetCDF C library
    hdf5_hl                              # HDF5 high-level library
    hdf5                                 # HDF5 library
    z                                    # zlib library
)

