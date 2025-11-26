#!/bin/bash

# Build script for BoJack: Spiraling Out (C++ Edition)

echo "Building BoJack: Spiraling Out..."

# Create build directory
mkdir -p build
cd build

# Run CMake
cmake ..
if [ $? -ne 0 ]; then
    echo "CMake configuration failed!"
    exit 1
fi

# Build
make
if [ $? -ne 0 ]; then
    echo "Build failed!"
    exit 1
fi

echo "Build successful!"
echo "Run the game with: ./build/bojack_game"
