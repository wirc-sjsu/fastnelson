# Nelson model implementation in NFDRS

Isolated NFDRS Nelson model for testing GPU implementation.

### Dependencies
| Name        | Version     |
| ----------- | ----------- |
| CMake       | 3.25.1      |
| nvc++       | 23.11       |

**Note**: The nvc++ compiler is part of NVIDIA's HPC SDK (v23.11)


### How to run the code

1. Import the necessary Modules:
```bash
module load cmake-3.25.1-gcc-10.2.0-sgz3pso
module load nvhpc/23.11
```
2. `cd` into the root directory which is `/nelson_model`
3. Create a `/build` directory and `cd` into that using:
```bash
mkdir build && cd build
```
4. Run `cmake` in this directory
```bash
cmake ..
```
5. Build the project by running `make`
```bash
make
```
6. Create a link to the dataset in the main directory
```bash
ln -s ../weather_CHOC1_2022.csv ./data.csv
```
7. Run the executable
```bash
./test_nelson_model
```

### Running on different cores
To run the code on a **Single Core CPU**, use the following flags in 
the `CMakeLists.txt` file:
```cmake
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -acc=host -gpu=managed -Minfo=accel")
```

To run the code on a **Multi-Core CPU**, use the following flags in 
the `CMakeLists.txt` file:
```cmake
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -acc=multicore -gpu=managed -Minfo=accel")
```

To run the code on a **GPU**, use the following flags in 
the `CMakeLists.txt` file:
```cmake
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -stdpar=gpu -acc -gpu=managed -Minfo=accel")
```

### Additional Resources:
* [Pseudo Random Number Generation by Lightweight Threads](https://www.openacc.org/blog/pseudo-random-number-generation-lightweight-threads)
* [3 Versatile OpenACC Interoperability Techniques](https://developer.nvidia.com/blog/3-versatile-openacc-interoperability-techniques/)
* [OpenACC Resources](https://www.openacc.org/resources)
