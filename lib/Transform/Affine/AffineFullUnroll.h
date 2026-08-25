#ifndef LIB_TRANSFORM_AFFINE_AFFINEFULLUNROLL_H_
#define LIB_TRANSFORM_AFFINE_AFFINEFULLUNROLL_H_

#include "mlir/Dialect/Func/IR/FuncOps.h"
#include "mlir/Pass/Pass.h"

namespace mlir {
namespace tutorial {

// Passes.h.inc is generated from Passes.td at build time. It holds three
// separate sections, and the #define picks which one gets pasted in here.
// GEN_PASS_DECL (no pass name) asks for the declarations of *every* pass in
// Passes.td at once:
//
//     std::unique_ptr<Pass> createAffineFullUnroll();
//     std::unique_ptr<Pass> createAffineFullUnrollPatternRewrite();
//
// The flag names, help text and base classes that we used to write by hand
// are all generated now.
#define GEN_PASS_DECL
#include "lib/Transform/Affine/Passes.h.inc"

} // namespace tutorial
} // namespace mlir

#endif // LIB_TRANSFORM_AFFINE_AFFINEFULLUNROLL_H_
