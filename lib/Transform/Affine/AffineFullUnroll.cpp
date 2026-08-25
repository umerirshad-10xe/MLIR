#include "lib/Transform/Affine/AffineFullUnroll.h"

#include "mlir/Dialect/Affine/IR/AffineOps.h"
#include "mlir/Dialect/Affine/LoopUtils.h"
#include "mlir/IR/PatternMatch.h"
#include "mlir/Transforms/GreedyPatternRewriteDriver.h"

namespace mlir {
namespace tutorial {

// The second section of the generated file: the base classes our passes
// inherit from, holding all the boilerplate we used to write by hand.
//
// Unlike GEN_PASS_DECL in the header, there is no bare "GEN_PASS_DEF" that
// covers everything — each pass must be named. One #include is still enough:
// the file is pasted once and both sections are switched on.
#define GEN_PASS_DEF_AFFINEFULLUNROLL
#define GEN_PASS_DEF_AFFINEFULLUNROLLPATTERNREWRITE
#include "lib/Transform/Affine/Passes.h.inc"

// Short names for the two things we need from the affine dialect.
using mlir::affine::AffineForOp;
using mlir::affine::loopUnrollFull;

// The class name comes from "def AffineFullUnroll" in Passes.td: TableGen
// generated impl::AffineFullUnrollBase for us to inherit from.
struct AffineFullUnroll : impl::AffineFullUnrollBase<AffineFullUnroll> {
    // Reuse the generated constructors as our own.
    using AffineFullUnrollBase::AffineFullUnrollBase;

    // The only method we still have to write.
    void runOnOperation() override {
        // getOperation() gives us the function this pass was handed.
        //
        // walk() visits every operation nested inside it. The lambda's
        // parameter type is the filter: because it takes an AffineForOp,
        // walk() calls it only for affine.for operations.
        getOperation().walk([&](AffineForOp op) {
            // loopUnrollFull is a utility MLIR already provides. It does the
            // actual work; our pass only has to find the loops and call it.
            //
            // MLIR does not use C++ exceptions. Functions return a
            // LogicalResult that you test with failed().
            if (failed(loopUnrollFull(op))) {
                op.emitError("unrolling failed");
                signalPassFailure();
            }
        });
    }
};

// ---------------------------------------------------------------------------
// The same transformation as a rewrite pattern.
// ---------------------------------------------------------------------------

// A rewrite pattern is a rule: "when you see this operation, rewrite it like
// so". We no longer search for loops ourselves — the rewrite engine does that.
struct AffineFullUnrollPattern : public OpRewritePattern<AffineForOp> {
    // OpRewritePattern<AffineForOp> means this rule only applies to affine.for.
    //
    // The "benefit" is how desirable this rule is when several rules could
    // apply to the same operation. Higher benefit runs first. With only one
    // pattern it makes no difference; it matters in step 2.4.
    AffineFullUnrollPattern(MLIRContext *context)
        : OpRewritePattern<AffineForOp>(context, /*benefit=*/1) {}

    // Called by the engine for every affine.for it finds. Returning success()
    // means "I changed something"; failure() means "this rule did not apply".
    LogicalResult matchAndRewrite(AffineForOp op,
                                  PatternRewriter &rewriter) const override {
        return loopUnrollFull(op);
    }
};

struct AffineFullUnrollPatternRewrite
    : impl::AffineFullUnrollPatternRewriteBase<AffineFullUnrollPatternRewrite> {
    using AffineFullUnrollPatternRewriteBase::
        AffineFullUnrollPatternRewriteBase;

    void runOnOperation() override {
        // Collect the rules we want applied. Here there is only one.
        RewritePatternSet patterns(&getContext());
        patterns.add<AffineFullUnrollPattern>(&getContext());

        // The greedy driver applies every pattern to every operation, over and
        // over, until a full sweep changes nothing. That fixpoint loop is why
        // nested loops are handled without us writing any traversal code.
        //
        // (void) discards the result: no pattern applying is not an error.
        (void)applyPatternsGreedily(getOperation(), std::move(patterns));
    }
};

} // namespace tutorial
} // namespace mlir
