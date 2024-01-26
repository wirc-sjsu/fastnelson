cmake_minimum_required(VERSION 3.10)

project (
    NelsonModel
    VERSION 1.0.0
    LANGUAGES CXX CUDA
)

# Set build type
set(CMAKE_BUILD_TYPE Release)
# set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 17)

# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -acc=host -gpu=managed -Minfo=accel")
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -acc=multicore -gpu=managed -Minfo=accel")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -stdpar=gpu -acc -gpu=managed -Minfo=accel")

# Add the CPP files to the executable
add_executable(test_nelson_model 
                ${CMAKE_SOURCE_DIR}/main.cpp
                ${CMAKE_SOURCE_DIR}/deadfuelmoisture.cpp
                ${CMAKE_SOURCE_DIR}/dfmcalcstate.cpp
)