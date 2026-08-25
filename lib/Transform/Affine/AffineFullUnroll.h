#ifndef LIB_TRANSFORM_AFFINE_AFFINEFULLUNROLL_H_
#define LIB_TRANSFORM_AFFINE_AFFINEFULLUNROLL_H_

#include "mlir/Dialect/Func/IR/FuncOps.h"
#include "mlir/Pass/Pass.h"

namespace mlir {
namespace tutorial {

// A pass that replaces every affine.for loop with its body repeated once per
// iteration, so no loop is left.
//
// PassWrapper supplies the boilerplate every MLIR pass needs. Its two template
// arguments are:
//   1. this class itself, so the base can create copies of it
//   2. OperationPass<func::FuncOp>, meaning "run me once per function"
class AffineFullUnrollPass
    : public PassWrapper<AffineFullUnrollPass,
                         OperationPass<mlir::func::FuncOp>> {
  public:
    // The command-line flag: --affine-full-unroll
    StringRef getArgument() const final { return "affine-full-unroll"; }

    // The one-line help text shown by --help.
    StringRef getDescription() const final {
        return "Fully unroll all affine loops";
    }

    // The transformation itself. Written in AffineFullUnroll.cpp.
    void runOnOperation() override;
};

// Exactly the same transformation, written a different way: instead of
// searching the function ourselves, we describe a rewrite rule and let MLIR's
// rewrite engine find the loops for us.
class AffineFullUnrollPassAsPatternRewrite
    : public PassWrapper<AffineFullUnrollPassAsPatternRewrite,
                         OperationPass<mlir::func::FuncOp>> {
  public:
    StringRef getArgument() const final {
        return "affine-full-unroll-rewrite";
    }

    StringRef getDescription() const final {
        return "Fully unroll all affine loops, using rewrite patterns";
    }

    void runOnOperation() override;
};

} // namespace tutorial
} // namespace mlir

#endif // LIB_TRANSFORM_AFFINE_AFFINEFULLUNROLL_H_
