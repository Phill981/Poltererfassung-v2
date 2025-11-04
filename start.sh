#!/bin/bash

# Wood Vision App - Start Script
# This script builds and runs the Wood Vision application

set -e  # Exit on error

echo "================================"
echo "Wood Vision App - Start Script"
echo "================================"
echo ""

# Check if build directory exists
if [ ! -d "build" ]; then
    echo "Creating build directory..."
    mkdir build
fi

cd build

echo "Running CMake configuration..."
cmake .. -DCMAKE_BUILD_TYPE=Release

echo ""
echo "Building application..."
# Detect number of CPU cores (works on both Linux and macOS)
if command -v nproc >/dev/null 2>&1; then
    CORES=$(nproc)
elif command -v sysctl >/dev/null 2>&1; then
    CORES=$(sysctl -n hw.ncpu)
else
    CORES=4
fi
cmake --build . --config Release -j${CORES}

echo ""
echo "Build completed successfully!"
echo ""

# Copy config and assets if needed
if [ ! -f "config.json" ]; then
    echo "Copying configuration files..."
    cp ../config.json .
    cp -r ../assets .
fi

echo "Starting Wood Vision App..."
echo ""
./WoodVisionApp

echo ""
echo "Application closed."
