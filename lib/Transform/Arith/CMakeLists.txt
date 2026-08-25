# Run mlir-tblgen on Passes.td and write build/lib/Transform/Arith/Passes.h.inc.
# -name Arith is what makes the generated aggregate function be called
# registerArithPasses().
set(LLVM_TARGET_DEFINITIONS Passes.td)
mlir_tablegen(Passes.h.inc -gen-pass-decls -name Arith)
add_public_tablegen_target(TutorialArithPassesIncGen)

add_library(MulToAdd MulToAdd.cpp)

# Generate Passes.h.inc before compiling anything that includes it.
add_dependencies(MulToAdd TutorialArithPassesIncGen)

target_link_libraries(MulToAdd
    PUBLIC
    MLIRArithDialect   # arith.muli, arith.addi, arith.constant
    MLIRFuncDialect    # func.func, the operation this pass runs on
    MLIRPass           # the Pass base classes
    MLIRTransformUtils # applyPatternsGreedily(), the rewrite engine
)
