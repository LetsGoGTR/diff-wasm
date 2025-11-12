#!/bin/bash
set -e

echo "Building diff-wasm..."

# Setup Emscripten environment if not already set
if [ -z "$EMSDK" ]; then
    if [ -f "$HOME/emsdk/emsdk_env.sh" ]; then
        source "$HOME/emsdk/emsdk_env.sh"
    else
        echo "Error: Emscripten SDK not found. Please install emsdk first."
        exit 1
    fi
fi

# Create build directory
mkdir -p build
cd build

# Run CMake with Emscripten
emcmake cmake .. \
    -DCMAKE_BUILD_TYPE=Release

# Build
emmake make -j$(nproc)

# Copy output files to dist
mkdir -p ../dist
cp diff-wasm.js ../dist/
cp diff-wasm.wasm ../dist/

# Also copy to examples for static website
cp diff-wasm.js ../examples/
cp diff-wasm.wasm ../examples/

echo "Build complete!"
echo "  dist/diff-wasm.js"
echo "  dist/diff-wasm.wasm"
echo "  examples/diff-wasm.js"
echo "  examples/diff-wasm.wasm"
