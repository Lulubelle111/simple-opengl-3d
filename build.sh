#!/bin/bash

# --- Configuration ---
PROJECT_ROOT=$(pwd) # Assumes the script is run from the project root
BUILD_DIR="build"
EXECUTABLE_NAME="My3DEngine" # As defined in project(My3DEngine ...)
# Check if CMake is configured to output to a 'bin' subdirectory
# Adjust this path based on your CMAKE_RUNTIME_OUTPUT_DIRECTORY setting
# If you have: set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
# Then set EXECUTABLE_SUBDIR="bin"
# Otherwise, if executable is directly in build/, set it to empty ""
EXECUTABLE_SUBDIR="" # Set to "bin" if your executable goes into build/bin/


# --- Colors for output ---
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[0;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color


echo -e "${BLUE}--- Starting Build Process ---${NC}"

# 1. Clean the build directory
echo -e "${YELLOW}1. Cleaning build directory: ${BUILD_DIR}/${NC}"
if [ -d "$BUILD_DIR" ]; then
    rm -rf "$BUILD_DIR"
    echo -e "${GREEN}   ${BUILD_DIR}/ removed.${NC}"
else
    echo -e "${YELLOW}   ${BUILD_DIR}/ does not exist, skipping removal.${NC}"
fi

mkdir -p "$BUILD_DIR" # Ensure build directory exists
if [ $? -ne 0 ]; then
    echo -e "${RED}Error: Failed to create build directory. Exiting.${NC}"
    exit 1
fi

echo -e "${YELLOW}2. Changing to build directory and configuring CMake...${NC}"
cd "$BUILD_DIR" || { echo -e "${RED}Error: Could not change to build directory. Exiting.${NC}"; exit 1; }

# 2. Configure CMake
cmake ..
if [ $? -ne 0 ]; then
    echo -e "${RED}CMake configuration failed. Please check CMakeLists.txt and dependencies.${NC}"
    exit 1
fi

echo -e "${YELLOW}3. Building project...${NC}"

# 3. Build the project
make
if [ $? -ne 0 ]; then
    echo -e "${RED}Build failed. Please check compilation errors.${NC}"
    exit 1
fi

echo -e "${GREEN}Build successful!${NC}"

# 4. Run the executable
echo -e "${YELLOW}4. Running the executable...${NC}"

# Go back to the project root to ensure correct relative paths for assets/shaders
cd "$PROJECT_ROOT" || { echo -e "${RED}Error: Could not return to project root. Exiting.${NC}"; exit 1; }

# Construct the path to the executable
if [ -n "$EXECUTABLE_SUBDIR" ]; then
    EXECUTABLE_PATH="./${BUILD_DIR}/${EXECUTABLE_SUBDIR}/${EXECUTABLE_NAME}"
else
    EXECUTABLE_PATH="./${BUILD_DIR}/${EXECUTABLE_NAME}"
fi

if [ -f "$EXECUTABLE_PATH" ]; then
    "$EXECUTABLE_PATH"
else
    echo -e "${RED}Error: Executable not found at ${EXECUTABLE_PATH}. Check EXECUTABLE_SUBDIR in script.${NC}"
    exit 1
fi

echo -e "${BLUE}--- Build Process Finished ---${NC}"