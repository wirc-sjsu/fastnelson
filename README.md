# Nelson model implementation in NFDRS

Isolate NFDRS Nelson model for testing GPU implementation.

### How to install using CMake

1. Create a directory where to build the code
```
mkdir build && cd build
```
2. Create Makefile using CMake by doing:
```
cmake ..
```
3. Install Nelson model code by doing:
```
make
```

This creates an executable called test_nelson_model in the same build folder. You need to link the sample dataset in the main directory and run the code by doing:
```
ln -s ../weather_CHOC1_2022.csv ./data.csv
./test_nelson_model
```


```
cd nelson_model/

module load cmake-3.25.1-gcc-10.2.0-sgz3pso
module load nvhpc/23.11

rm -rf build
mkdir build && cd build
cmake ..
make
ln -s ../weather_CHOC1_2022.csv ./data.csv
./test_nelson_model

cd .. && rm -rf build

nsys profile -f true -o full_profile ./test_nelson_model
nsys profile -t cuda,openacc -f true -o acc_profile ./test_nelson_model
```

/cm/shared/cos/apps/nvidia/hpc-sdk/23.11/Linux_x86_64/23.11