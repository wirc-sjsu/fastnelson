project(
    DFM
    VERSION 1.0.0
    LANGUAGES CXX CUDA
)

# Compiler flags for GPU (A100 or GH200)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -stdpar=gpu -acc -gpu=managed -Minfo=accel")

# Add the executable and source files
add_executable(${PROJECT_NAME}
    src/main.cpp
    src/deadfuelmoisture.cpp
    src/dfmcalcstate.cpp
)

# Include directories
target_include_directories(${PROJECT_NAME} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include  # Local include directory
    ${THIRD_PARTY_DIR}/include           # Include third_party include directory
)

# Link directories
target_link_directories(${PROJECT_NAME} PRIVATE
    ${THIRD_PARTY_DIR}/lib               # Link to third_party lib directory
)

# Link libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
    netcdf_c++4                          # NetCDF C++ library
    netcdf                               # NetCDF C library
    hdf5_hl                              # HDF5 high-level library
    hdf5                                 # HDF5 library
    z                                    # zlib library
)
