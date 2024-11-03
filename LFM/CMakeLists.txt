project(
    LFM
    VERSION 1.0.0
    LANGUAGES CXX CUDA
)

# Add the executable and source files
add_executable(${PROJECT_NAME}
    src/main.cpp
    src/livefuelmoisture.cpp
    src/lfmcalcstate.cpp
)

# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -stdpar -acc=multicore -Minfo=accel")

# Include directories
target_include_directories(${PROJECT_NAME} PUBLIC
    include/                             # Local include directory
    ${THIRD_PARTY_DIR}/include           # Include third_party include directory
    ${CMAKE_SOURCE_DIR}/Calc/include     # Include utctime include directory
)

# Link directories
target_link_directories(${PROJECT_NAME} PRIVATE
    ${THIRD_PARTY_DIR}/lib               # Link to third_party lib directory
    ${CMAKE_SOURCE_DIR}/build/Calc
)

# Link libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
    netcdf_c++4                          # NetCDF C++ library
    netcdf                               # NetCDF C library
    hdf5_hl                              # HDF5 high-level library
    hdf5                                 # HDF5 library
    z                                    # zlib library
    utctime                              # utctime library
    Calc
)

# add_library(lfm STATIC
#     src/lfmcalcstate.cpp
#     src/livefuelmoisture.cpp
#     include/livefuelmoisture.h
#     include/lfmcalcstate.h
# )
