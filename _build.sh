#!/bin/sh
#
# Usage:  ./_build.sh /path/to/llvm-project/build
#
# The argument is the directory where LLVM and MLIR were already built.

set -e

LLVM_BUILD_DIR=$1

if [ -z "$LLVM_BUILD_DIR" ]; then
    echo "usage: $0 /path/to/llvm-project/build"
    exit 1
fi

# Configure: -S is the source directory, -B is the build directory.
cmake -G Ninja -S . -B build \
    -DLLVM_DIR="$LLVM_BUILD_DIR/lib/cmake/llvm" \
    -DMLIR_DIR="$LLVM_BUILD_DIR/lib/cmake/mlir" \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_C_COMPILER_LAUNCHER=ccache \
    -DCMAKE_CXX_COMPILER_LAUNCHER=ccache

# Compile everything.
cmake --build build

# Run the tests.
cmake --build build --target check-mlir

# Let clangd find our compile flags.
ln -fs build/compile_commands.json
