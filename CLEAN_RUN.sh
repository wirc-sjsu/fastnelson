#!/bin/bash
set -x #echo on

module purge
module load cmake-3.25.1-gcc-10.2.0-sgz3pso
# module load nvhpc/23.11
module load nvhpc/24.1
# export LIB_DIR=/home/016950414/Nelson_Libs_HPC
export LIB_DIR=/home/016950414/Nelson_Libs_HPC_GH
export PATH=$LIB_DIR/nvc/bin:$PATH
export LD_LIBRARY_PATH=$LIB_DIR/nvc/lib:$LD_LIBRARY_PATH

rm -rf build
mkdir build && cd build
cmake ..
make
ln -s ../weather_CHOC1_2022.csv ./data.csv
ln -s ../nelson_model_gridded_input_2019.nc ./data.nc
./test_nelson_model