#!/bin/bash

# Build script for generating coverage reports

set -e

echo "Building project with coverage enabled..."

# Check if we are in the project root directory
if [ ! -f "README.md" ]; then
    echo "Error: This script must be run from the project root directory."
    exit 1
fi

# Create build directory if it doesn't exist
if [ ! -d "build" ]; then
    mkdir build
fi

cd build

# Configure with coverage enabled
cmake -DENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug ..

# Build the project
make -j$(nproc)
make coverage

echo "Build complete. To generate coverage report, run:"
echo "  cd build"
echo "  make coverage"
echo ""
echo "The coverage report will be available at:"
echo "  build/coverage/html/index.html"
