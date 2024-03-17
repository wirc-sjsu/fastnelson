cmake_minimum_required(VERSION 3.10)

project (
    NelsonModel
    VERSION 1.0.0
    LANGUAGES CXX CUDA
)

set(CMAKE_BUILD_TYPE Release)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)

# Run the code on Single Core CPU
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -acc=host -gpu=managed -Minfo=accel")

# Run the code on Multi Core CPU
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -acc=multicore -gpu=managed -Minfo=accel")

# Run the code on GPU (A100 or GH200)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -stdpar -acc -Minfo=accel")

# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -I/home/016950414/Nelson_Libs_HPC/nvc/include -I/home/016950414/Nelson_Libs_HPC/nvc/include")
# set(CMAKE_EXE_LINKER_FLAGS  "${CMAKE_EXE_LINKER_FLAGS} -L/home/016950414/Nelson_Libs_HPC/nvc/lib -lnetcdf_c++4 -lnetcdf")

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -I/home/016950414/Nelson_Libs_HPC_GH/nvc/include -I/home/016950414/Nelson_Libs_HPC_GH/nvc/include")
set(CMAKE_EXE_LINKER_FLAGS  "${CMAKE_EXE_LINKER_FLAGS} -L/home/016950414/Nelson_Libs_HPC_GH/nvc/lib -lnetcdf_c++4 -lnetcdf")

# Add the CPP files to the executable
add_executable(test_nelson_model 
                ${CMAKE_SOURCE_DIR}/main.cpp
                ${CMAKE_SOURCE_DIR}/deadfuelmoisture.cpp
                ${CMAKE_SOURCE_DIR}/dfmcalcstate.cpp)