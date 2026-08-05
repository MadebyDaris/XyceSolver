#!/bin/bash
set -e

echo "=== XyceSolver Automated Build Script ==="

# Default paths (can be overridden by environment variables)
XYCE_ROOT="${XYCE_ROOT:-$HOME/XyceInstall/Serial}"
TRILINOS_ROOT="${TRILINOS_ROOT:-$HOME/XyceLibs/Serial}"

echo "Using Xyce root: $XYCE_ROOT"
echo "Using Trilinos root: $TRILINOS_ROOT"

if [ ! -d "$XYCE_ROOT" ]; then
    echo "Warning: Xyce install not found at $XYCE_ROOT."
    echo "Make sure to build Xyce first or export XYCE_ROOT and TRILINOS_ROOT to correct paths."
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"

# Clean up previous build if requested
if [ "$1" == "--clean" ]; then
    echo "Cleaning previous build..."
    rm -rf "$BUILD_DIR"
fi

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

echo "Configuring CMake..."
cmake .. \
    -DXYCE_ROOT="$XYCE_ROOT" \
    -DTRILINOS_ROOT="$TRILINOS_ROOT" \
    -DCMAKE_BUILD_TYPE=Release

echo "Building XyceSolver..."
make -j$(nproc)

echo "=== Build Complete! ==="
echo "You can now run XyceSolver. Example:"
echo "$BUILD_DIR/XyceSolver"
