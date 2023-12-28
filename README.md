# Nelson model implementation in NFDRS

Isolate NFDRS Nelson model for testing GPU implementation.

### How to install using CMake
These instructions compile the code in folder FOF_UNIX.

1. Create a directory where to build the code
```
mkdir build
cd build
```
2. Create Makefile using CMake by doing:
```
cmake ..
```
3. Install FOFEM code by doing:
```
make
```

This creates an executable called test_nelson_model in the same build folder. You need to link the sample dataset in the main directory and run the code by doing:
```
ln -s ../weather_CHOC1_2022.csv ./data.csv
./test_nelson_model
```
