#ifndef LIB_TRANSFORM_AFFINE_PASSES_TD_
#define LIB_TRANSFORM_AFFINE_PASSES_TD_

include "mlir/Pass/PassBase.td"

// "def" means: generate code for this. The name AffineFullUnroll becomes the
// generated C++ class name AffineFullUnrollBase.
//
// Pass<"flag", "op"> gives the command-line flag and which operation the pass
// runs on. Leaving the second argument out would make it run on any operation.
def AffineFullUnroll : Pass<"affine-full-unroll", "func::FuncOp"> {
    let summary = "Fully unroll all affine loops";
    let description = [{
        Replaces every affine.for loop with its body repeated once per
        iteration, so no loop remains.
    }];
    let dependentDialects = ["mlir::affine::AffineDialect"];
}

def AffineFullUnrollPatternRewrite
        : Pass<"affine-full-unroll-rewrite", "func::FuncOp"> {
    let summary = "Fully unroll all affine loops, using rewrite patterns";
    let description = [{
        Same result as affine-full-unroll, but expressed as a rewrite rule
        applied by MLIR's greedy pattern rewrite engine.
    }];
    let dependentDialects = ["mlir::affine::AffineDialect"];
}

#endif // LIB_TRANSFORM_AFFINE_PASSES_TD_
