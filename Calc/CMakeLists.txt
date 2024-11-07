project(
    Calc
    VERSION 1.0.0
    LANGUAGES CXX CUDA
)

add_library(${PROJECT_NAME} STATIC
    src/nfdrs4.cpp
    include/nfdrs4.h
    include/nfdrs4statesizes.h
    # src/nfdrs4calcstate.cpp
)

# Include directories
target_include_directories(${PROJECT_NAME} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include  # Local include directory
    ${THIRD_PARTY_DIR}/include           # Include third_party include directory
    utctime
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

    utctime                              # utctime library
)

# --------------------------------------------------------------------------------------------------------------
# Add the executable for the Calc project
add_executable(${PROJECT_NAME}_exe 
    src/main.cpp
)

# Include directories
target_include_directories(${PROJECT_NAME}_exe PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include  # Local include directory
)

# Link the executable with the Calc library
target_link_libraries(${PROJECT_NAME}_exe PRIVATE ${PROJECT_NAME})

# Optionally, set the output name of the executable
set_target_properties(${PROJECT_NAME}_exe PROPERTIES OUTPUT_NAME ${PROJECT_NAME})