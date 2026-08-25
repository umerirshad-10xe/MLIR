#ifndef LIB_TRANSFORM_ARITH_PASSES_H_
#define LIB_TRANSFORM_ARITH_PASSES_H_

#include "lib/Transform/Arith/MulToAdd.h"

namespace mlir {
namespace tutorial {

// Defines registerArithPasses(), which registers every pass in
// lib/Transform/Arith/Passes.td. The "Arith" comes from the "-name Arith"
// flag in CMakeLists.txt.
#define GEN_PASS_REGISTRATION
#include "lib/Transform/Arith/Passes.h.inc"

} // namespace tutorial
} // namespace mlir

#endif // LIB_TRANSFORM_ARITH_PASSES_H_
