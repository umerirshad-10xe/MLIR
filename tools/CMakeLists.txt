# Build the tutorial-opt binary from a single source file.
add_llvm_executable(tutorial-opt tutorial-opt.cpp)

# Libraries tutorial-opt needs. Our own pass libraries get added to this list
# as we write them.
target_link_libraries(tutorial-opt
    PRIVATE
    MLIRPoly10x              # our poly10x dialect
    AffineFullUnroll         # our --affine-full-unroll pass
    MulToAdd                 # our --mul-to-add pass
    MLIROptLib               # MlirOptMain()
    MLIRRegisterAllDialects  # registerAllDialects()
    MLIRRegisterAllPasses    # registerAllPasses()
)
