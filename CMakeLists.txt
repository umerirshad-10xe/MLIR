cmake_minimum_required(VERSION 3.20.0)

project(mlir-tutorial LANGUAGES CXX C)

# Write build/compile_commands.json so clangd (and your IDE) can find headers.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 17 CACHE STRING "C++ standard to conform to")

# Locate the already-built LLVM and MLIR.
# The paths are passed on the command line by _build.sh as -DLLVM_DIR / -DMLIR_DIR.
find_package(MLIR REQUIRED CONFIG)

message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")
message(STATUS "Using MLIRConfig.cmake in: ${MLIR_DIR}")

# Make LLVM's and MLIR's helper functions available, such as add_llvm_executable().
list(APPEND CMAKE_MODULE_PATH "${MLIR_CMAKE_DIR}")
include(AddLLVM)
include(AddMLIR)
include(TableGen)   # mlir_tablegen(), for generating pass boilerplate

# Where the compiler looks for #include files.
include_directories(${LLVM_INCLUDE_DIRS})   # for #include "llvm/..."
include_directories(${MLIR_INCLUDE_DIRS})   # for #include "mlir/..."
include_directories(${PROJECT_SOURCE_DIR})  # for #include "lib/..."
include_directories(${PROJECT_BINARY_DIR})  # for #include ".../Passes.h.inc"

# Order matters: lib/ defines the pass libraries, and tools/ links against them.
add_subdirectory(lib)
add_subdirectory(tools)
add_subdirectory(tests)
