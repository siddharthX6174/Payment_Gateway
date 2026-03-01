#!/bin/bash

# Build script for Payment Gateway

set -e  # Exit on error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}========================================${NC}"
echo -e "${GREEN}Payment Gateway Build Script${NC}"
echo -e "${GREEN}========================================${NC}"

# Create build directory
BUILD_DIR="build"
if [ -d "$BUILD_DIR" ]; then
    echo -e "${YELLOW}Cleaning existing build directory...${NC}"
    rm -rf "$BUILD_DIR"
fi

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# Configure with CMake
echo -e "${GREEN}Configuring project with CMake...${NC}"
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
echo -e "${GREEN}Building project...${NC}"
make -j$(nproc)

# Run tests if available
if [ -f "payment_tests" ]; then
    echo -e "${GREEN}Running tests...${NC}"
    ./payment_tests
else
    echo -e "${YELLOW}Tests not available (Google Test not found)${NC}"
fi

echo -e "${GREEN}========================================${NC}"
echo -e "${GREEN}Build completed successfully!${NC}"
echo -e "${GREEN}========================================${NC}"
echo -e "Executable: ${BUILD_DIR}/bin/payment_demo"
