#!/bin/bash

# Build script for generating coverage reports

set -e

echo "Creating a clean build directory and building project..."

# Check if we are in the project root directory
if [ ! -f "README.md" ]; then
    echo "Error: This script must be run from the project root directory."
    exit 1
fi

# Remove existing build directory if it exists
if [ -d "build" ]; then
    rm -rf build
fi

# Check if the command is coverage
if [ "$1" = "coverage" ]; then
    ./scripts/build_coverage.sh
    exit 0
fi


./scripts/build.sh
exit 0



