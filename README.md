# FastNelson accelerated Nelson model implementation from NFDRSv4

Isolated NFDRSv4 Nelson model for multi-CPU and GPU acceleration using OpenACC.

### Dependencies
| Name        | Version     |
| ----------- | ----------- |
| CMake       | >= 3.10     |
| nvc++       | 24.7        |

**Note**: The nvc++ compiler is part of NVIDIA's HPC SDK


### Bulding and Running the Code
1. Import the necessary modules (`cmake` and `nvhpc`)
   
Example:
```bash
module load cmake/3.24.2
module load nvhpc/24.7
```
2. `cd` into `scripts/` and run `install_libs.sh`

3. `cd` into the root directory which is `nelson_model/`
   
4. Create a `build/` directory and `cd` into that using: `mkdir build && cd build`
   
5. Run `cmake` in this directory: `cmake ..`
   
6. Build the project by running `make`
   
7. Create a link to the dataset in the main directory:
   
```bash
ln -sf ../../data/nelson_model_gridded_input_2019.nc input_dfm.nc
```

8. Run the executable: `cd DFM && ./DFM`


### Running on different cores
To run the code on a **Single Core CPU**, use the following flags in the `CMakeLists.txt` file of the `DFM/` sub-module:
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
