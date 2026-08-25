add_library(AffineFullUnroll AffineFullUnroll.cpp)

target_link_libraries(AffineFullUnroll
    PUBLIC
    MLIRAffineDialect  # the affine.for operation
    MLIRAffineUtils    # loopUnrollFull()
    MLIRFuncDialect    # func.func, the operation this pass runs on
    MLIRPass           # PassWrapper
    MLIRTransformUtils # applyPatternsGreedily(), the rewrite engine
)
