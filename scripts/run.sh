#!/bin/bash

set -e  # Exit immediately if a command exits with a non-zero status

# Define color codes
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'  # No Color (reset to default)

# Clear any existing modules (adjust based on your environment)
module purge

# Load required modules
module load nvhpc/24.5
module load cmake

cd ..

# Create a build directory
mkdir -p build
cd build

# Run CMake
cmake ..

# Build the project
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