#include "lib/Dialect/Poly10x/Poly10xDialect.h"

// Generated from Poly10xDialect.td by "-gen-dialect-defs".
// This defines the bodies of the methods declared in Poly10xDialect.h.inc,
// including the constructor. The constructor calls initialize(), which we
// must supply ourselves — see below.
#include "lib/Dialect/Poly10x/Poly10xDialect.cpp.inc"

namespace mlir {
namespace tutorial {
namespace poly10x {

// Called once when the dialect is loaded. This is where a dialect announces
// the types and operations it owns. Ours has none yet, so the body is empty.
void Poly10xDialect::initialize() {}

} // namespace poly10x
} // namespace tutorial
} // namespace mlir
