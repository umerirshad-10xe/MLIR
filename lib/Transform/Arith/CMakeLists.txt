add_library(MulToAdd MulToAdd.cpp)

target_link_libraries(MulToAdd
    PUBLIC
    MLIRArithDialect   # arith.muli, arith.addi, arith.constant
    MLIRFuncDialect    # func.func, the operation this pass runs on
    MLIRPass           # PassWrapper
    MLIRTransformUtils # applyPatternsGreedily(), the rewrite engine
)
