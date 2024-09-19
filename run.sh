#!/bin/bash

set -e  # Exit immediately if a command exits with a non-zero status

# Define color codes
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'  # No Color (reset to default)

echo -e "${BLUE}Loading necessary modules...${NC}"
module purge
# module load cmake-3.25.1-gcc-10.2.0-sgz3pso
module load nvhpc/24.1

echo -e "${BLUE}Setting up environment variables...${NC}"
export LIB_DIR="/home/016950414/Nelson_Libs_HPC_GH200/nvc"
export PATH="$LIB_DIR/bin:$PATH"
export LD_LIBRARY_PATH="$LIB_DIR/lib:$LD_LIBRARY_PATH"

echo -e "${BLUE}Creating and entering the build directory...${NC}"
mkdir -p build
cd build

echo -e "${BLUE}Configuring the project with CMake...${NC}"
cmake -DCMAKE_PREFIX_PATH="$LIB_DIR" ..

echo -e "${BLUE}Building the project...${NC}"
make

echo -e "${BLUE}Setting up data files...${NC}"
ln -sf ../data/weather_CHOC1_2022.csv data.csv
ln -sf ../data/nelson_model_gridded_input_2019.nc data.nc

echo -e "${BLUE}Running the application...${NC}"
./test_nelson_model

# Nsight Debugging
# echo -e "${BLUE}Profiling with Nsight Systems...${NC}"
# nsys profile -f true -o full_profile ./build/test_nelson_model
# nsys profile -t cuda,openacc -f true -o acc_profile ./build/test_nelson_model
# nsys-gui
