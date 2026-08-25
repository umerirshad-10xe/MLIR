#ifndef LIB_TRANSFORM_AFFINE_PASSES_H_
#define LIB_TRANSFORM_AFFINE_PASSES_H_

#include "lib/Transform/Affine/AffineFullUnroll.h"

namespace mlir {
namespace tutorial {

// The third section of the generated file. It defines one register function
// per pass, plus registerAffinePasses() which calls all of them. The "Affine"
// in that name comes from the "-name Affine" flag in CMakeLists.txt.
#define GEN_PASS_REGISTRATION
#include "lib/Transform/Affine/Passes.h.inc"

} // namespace tutorial
} // namespace mlir

#endif // LIB_TRANSFORM_AFFINE_PASSES_H_
