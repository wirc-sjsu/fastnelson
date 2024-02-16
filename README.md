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

### How does the code work?
The code uses `OpenACC` to parallelize the code and run it on the GPU.
The idea is that we have a `NxM` grid of Nelson Models (DeadFuelMoisture)
and we want to run these models in parallel for `T` timesteps. Because the
models depend on each timestep calculation for the next iteration, 
parallelizing the code in the time axis is not possible (since the code is
inherently sequential in that axis). However, each model in the grid of 
NxM models can be run parallelly since they run independently of each other.
Therefore, the `main.cpp` file first allocates the memory a grid of NxM 
models (for each fuel type: one hour, ten hour, etc). It initializes each 
of the models parallelly in an OpenACC `parallel loop` directive which just
runs each iteration of the loop parallelly on the target machine. By default,
the `parallel loop` directive only parallelizes the closest loop, so if there
are 2 nested loops, only the outer one will run in parallel (the inner one 
will run sequentially on each vector). In this case, we want the inner loop
to run parallelly as well (since we want all NxM models to run independently)
so we supply the `collapse(2)` clause as well.

The main source of performance drops when running a code on the GPU is due
to frequent data transfers between the GPU and CPU. This is why the entire
code in `main.cpp` is wrapped around an OpenACC `data` directive which 
essentially tells the compiler to keep the data in the GPU inside this data
region. This is why if you try to read the `medianRadialMoisture()` values 
you will get undefined or some random value (as the actual value is still on 
the GPU). As a result, we have to store the results in an array **on the 
GPU**, and, once all the timesteps are done, transfer that data to the CPU 
(which is done automatically once the code exits the `data` region). 
Normally, we would have to specify what data to transfer to and from the GPU 
when writing the data clause, but since we are using `managed memory`, the 
compiler handles this for us automatically.

There is still the issue of running a Random Number Generator inside a parallel
region (aka on the GPU). Normal random functions such as `rand()` do not work
on the GPU and need alternate solutions. Currently the code just avoids this by
hard-coding a value but if it is required, there are a couple of solutions. One is to 
generate a pseudo-random number on the GPU (one method is mentioned in additional
resources below). Another way is to use the cuRAND library in the HPC SDK, but this
is highly advised against (since it has a large overhead of keeping the state for RNG).

### Performance testing

These are the results I got for testing the code on the A100 chipset:

**Performance per timestep (T = 7545):**
| Grid Size   | Single Core CPU | Multi-Core CPU | A100 GPU |
|    :----:   |      :----:     |     :----:     |  :----:  |
| 1x1         | 0.18 ms         | 0.19 ms        | 8 ms     |
| 10x10       | 17 ms           | 1.7 ms         | 24 ms    |
| 50x50       | 440 ms          | 17 ms          | 31 ms    |
| 100x100     | 1775 ms         | 70 ms          | 32 ms    |
| 150x150     | 4000 ms         | 260 ms         | 88 ms    |
| 200x200     | 7100 ms         | 400 ms         | 192 ms   |
| 500x500     | 45000 ms        | 2000 ms        | 1135 ms  |


### Additional Resources:
* [Pseudo Random Number Generation by Lightweight Threads](https://www.openacc.org/blog/pseudo-random-number-generation-lightweight-threads)
* [3 Versatile OpenACC Interoperability Techniques](https://developer.nvidia.com/blog/3-versatile-openacc-interoperability-techniques/)
* [OpenACC Resources](https://www.openacc.org/resources)
