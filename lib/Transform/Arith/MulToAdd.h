#ifndef LIB_TRANSFORM_ARITH_MULTOADD_H_
#define LIB_TRANSFORM_ARITH_MULTOADD_H_

#include "mlir/Dialect/Func/IR/FuncOps.h"
#include "mlir/Pass/Pass.h"

namespace mlir {
namespace tutorial {

// Rewrites multiplication by a constant into repeated addition:
//
//     y = x * 8   becomes   a = x + x;  b = a + a;  y = b + b
//
// Some processors have no multiply instruction, or a very slow one, so a
// compiler may prefer a few additions instead.
class MulToAddPass
    : public PassWrapper<MulToAddPass, OperationPass<mlir::func::FuncOp>> {
  public:
    StringRef getArgument() const final { return "mul-to-add"; }

    StringRef getDescription() const final {
        return "Rewrite multiplication by a constant into repeated addition";
    }

    void runOnOperation() override;
};

} // namespace tutorial
} // namespace mlir

#endif // LIB_TRANSFORM_ARITH_MULTOADD_H_
