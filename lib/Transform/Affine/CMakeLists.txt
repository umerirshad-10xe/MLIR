# Run mlir-tblgen on Passes.td and write build/lib/Transform/Affine/Passes.h.inc.
# -name Affine is what makes the generated aggregate function be called
# registerAffinePasses().
set(LLVM_TARGET_DEFINITIONS Passes.td)
mlir_tablegen(Passes.h.inc -gen-pass-decls -name Affine)
add_public_tablegen_target(TutorialAffinePassesIncGen)

add_library(AffineFullUnroll AffineFullUnroll.cpp)

# Generate Passes.h.inc before compiling anything that includes it.
add_dependencies(AffineFullUnroll TutorialAffinePassesIncGen)

target_link_libraries(AffineFullUnroll
    PUBLIC
    MLIRAffineDialect  # the affine.for operation
    MLIRAffineUtils    # loopUnrollFull()
    MLIRFuncDialect    # func.func, the operation this pass runs on
    MLIRPass           # the Pass base classes
    MLIRTransformUtils # applyPatternsGreedily(), the rewrite engine
)
