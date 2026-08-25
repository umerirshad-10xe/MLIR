#include "lib/Transform/Affine/AffineFullUnroll.h"

#include "mlir/Dialect/Affine/IR/AffineOps.h"
#include "mlir/Dialect/Affine/LoopUtils.h"

namespace mlir {
namespace tutorial {

// Short names for the two things we need from the affine dialect.
using mlir::affine::AffineForOp;
using mlir::affine::loopUnrollFull;

void AffineFullUnrollPass::runOnOperation() {
    // getOperation() gives us the function this pass was handed.
    //
    // walk() visits every operation nested inside it. The lambda's parameter
    // type is the filter: because it takes an AffineForOp, walk() calls it
    // only for affine.for operations and skips everything else.
    getOperation().walk([&](AffineForOp op) {
        // loopUnrollFull is a utility MLIR already provides. It does the
        // actual work; our pass only has to find the loops and call it.
        //
        // MLIR does not use C++ exceptions. Functions return a LogicalResult
        // that you test with failed().
        if (failed(loopUnrollFull(op))) {
            op.emitError("unrolling failed");
            signalPassFailure();
        }
    });
}

} // namespace tutorial
} // namespace mlir
