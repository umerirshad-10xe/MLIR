#ifndef LIB_TRANSFORM_ARITH_PASSES_TD_
#define LIB_TRANSFORM_ARITH_PASSES_TD_

include "mlir/Pass/PassBase.td"

def MulToAdd : Pass<"mul-to-add", "func::FuncOp"> {
    let summary = "Rewrite multiplication by a constant into repeated addition";
    let description = [{
        Replaces multiplication by a constant with a chain of additions, for
        targets where multiplication is slow or missing.
    }];
    let dependentDialects = ["mlir::arith::ArithDialect"];
}

#endif // LIB_TRANSFORM_ARITH_PASSES_TD_
