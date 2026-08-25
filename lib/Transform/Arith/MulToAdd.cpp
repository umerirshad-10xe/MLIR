#include "lib/Transform/Arith/MulToAdd.h"

#include "mlir/Dialect/Arith/IR/Arith.h"
#include "mlir/IR/PatternMatch.h"
#include "mlir/Transforms/GreedyPatternRewriteDriver.h"

namespace mlir {
namespace tutorial {

// The base class our pass inherits from, generated from Passes.td.
#define GEN_PASS_DEF_MULTOADD
#include "lib/Transform/Arith/Passes.h.inc"

using arith::AddIOp;
using arith::ConstantOp;
using arith::MulIOp;

// Rule 1: when the constant is a power of two, split the multiplication in
// half and add the two halves together.
//
//     x * 8   ->   (x * 4) + (x * 4)
//
// Applying this over and over drives the constant down to 1, and x * 1 folds
// away to x, leaving only additions.
struct PowerOfTwoExpand : public OpRewritePattern<MulIOp> {
    // benefit = 2, higher than PeelFromMul below, so this rule is tried first.
    PowerOfTwoExpand(MLIRContext *context)
        : OpRewritePattern<MulIOp>(context, /*benefit=*/2) {}

    LogicalResult matchAndRewrite(MulIOp op,
                                  PatternRewriter &rewriter) const override {
        Value lhs = op.getOperand(0);
        Value rhs = op.getOperand(1);

        // Is the right-hand side a constant? getDefiningOp tells us which
        // operation produced this value, or null if it is a block argument.
        //
        // We only check the right side because MLIR's own canonicalization
        // already moves constants to the right of commutative operations.
        auto rhsDefiningOp = rhs.getDefiningOp<arith::ConstantIntOp>();
        if (!rhsDefiningOp)
            return failure();

        int64_t value = rhsDefiningOp.value();

        // A power of two has exactly one bit set, so value & (value - 1) == 0.
        // Require value >= 2: at 1 or 0 there is nothing left to split, and
        // halving forever would never terminate.
        bool isPowerOfTwo = value >= 2 && (value & (value - 1)) == 0;
        if (!isPowerOfTwo)
            return failure();

        // Build the replacement. Op::create(rewriter, ...) inserts the new
        // operation just before the one we are replacing. (Older MLIR spelled
        // this rewriter.create<Op>(...), which is now deprecated.)
        ConstantOp half = ConstantOp::create(
            rewriter, rhsDefiningOp.getLoc(),
            rewriter.getIntegerAttr(rhs.getType(), value / 2));
        MulIOp halfProduct = MulIOp::create(rewriter, op.getLoc(), lhs, half);
        AddIOp sum =
            AddIOp::create(rewriter, op.getLoc(), halfProduct, halfProduct);

        // Point everything that used the multiplication at the sum instead,
        // and delete the multiplication.
        rewriter.replaceOp(op, sum);
        return success();
    }
};

// Rule 2: when the constant is not a power of two, peel one copy off so the
// rest has a chance of becoming one.
//
//     x * 9   ->   (x * 8) + x
//
// Rule 1 then takes over on the x * 8.
struct PeelFromMul : public OpRewritePattern<MulIOp> {
    // benefit = 1, lower than PowerOfTwoExpand, so this is the fallback.
    PeelFromMul(MLIRContext *context)
        : OpRewritePattern<MulIOp>(context, /*benefit=*/1) {}

    LogicalResult matchAndRewrite(MulIOp op,
                                  PatternRewriter &rewriter) const override {
        Value lhs = op.getOperand(0);
        Value rhs = op.getOperand(1);

        auto rhsDefiningOp = rhs.getDefiningOp<arith::ConstantIntOp>();
        if (!rhsDefiningOp)
            return failure();

        int64_t value = rhsDefiningOp.value();

        // Only peel when there is something left afterwards. Below 2 the
        // folder handles it: x * 1 becomes x, x * 0 becomes 0.
        if (value < 2)
            return failure();

        // Because PowerOfTwoExpand has the higher benefit and was already
        // tried, we know `value` is not a power of two when we get here.
        ConstantOp lessOne = ConstantOp::create(
            rewriter, rhsDefiningOp.getLoc(),
            rewriter.getIntegerAttr(rhs.getType(), value - 1));
        MulIOp smallerProduct =
            MulIOp::create(rewriter, op.getLoc(), lhs, lessOne);
        AddIOp sum = AddIOp::create(rewriter, op.getLoc(), smallerProduct, lhs);

        rewriter.replaceOp(op, sum);
        return success();
    }
};

// The class name comes from "def MulToAdd" in Passes.td.
struct MulToAdd : impl::MulToAddBase<MulToAdd> {
    using MulToAddBase::MulToAddBase;

    void runOnOperation() override {
        RewritePatternSet patterns(&getContext());
        patterns.add<PowerOfTwoExpand>(&getContext());
        patterns.add<PeelFromMul>(&getContext());

        // The greedy driver keeps applying both rules until nothing changes.
        // Left-over constants that nothing uses are cleaned up automatically.
        (void)applyPatternsGreedily(getOperation(), std::move(patterns));
    }
};

} // namespace tutorial
} // namespace mlir
