#!/bin/bash

set -e  # Exit immediately if a command exits with a non-zero status

# Define color codes
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'  # No Color (reset to default)

echo -e "${BLUE}Cleaning up the project...${NC}"

# Remove the build directory if it exists
if [ -d "build" ]; then
    echo -e "${YELLOW}Removing build directory...${NC}"
    rm -rf build
fi

# Remove symbolic links or temporary data files
echo -e "${YELLOW}Removing symbolic links and temporary files...${NC}"
rm -f data.csv data.nc

echo -e "${GREEN}Clean-up completed successfully.${NC}"
