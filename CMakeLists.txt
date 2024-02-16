cmake_minimum_required(VERSION 3.10)

project (
    NelsonModel
    VERSION 1.0.0
    LANGUAGES CXX CUDA
)

set(CMAKE_BUILD_TYPE Release)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
SET(CMAKE_CXX_COMPILER /cm/shared/cos/apps/nvidia/hpc-sdk/23.11/Linux_x86_64/23.11/compilers/bin/nvc++)

# Run the code on Single Core CPU
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -acc=host -gpu=managed -Minfo=accel")

# Run the code on Multi Core CPU
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -acc=multicore -gpu=managed -Minfo=accel")

# Run the code on GPU
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -stdpar=gpu -acc -gpu=managed -Minfo=accel")

find_package(OpenACC REQUIRED)

# Add the CPP files to the executable
add_executable(test_nelson_model 
                ${CMAKE_SOURCE_DIR}/main.cpp
                ${CMAKE_SOURCE_DIR}/deadfuelmoisture.cpp
                ${CMAKE_SOURCE_DIR}/dfmcalcstate.cpp
)