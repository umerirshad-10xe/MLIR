#ifndef LIB_DIALECT_POLY10X_POLY10XDIALECT_TD_
#define LIB_DIALECT_POLY10X_POLY10XDIALECT_TD_

include "mlir/IR/DialectBase.td"

// A dialect is a namespace for a group of related types and operations.
// Right now this one is empty: it declares the name and nothing else.
def Poly10x_Dialect : Dialect {
    // The prefix used in the IR text: poly10x.add, !poly10x.poly, ...
    let name = "poly10x";

    let summary = "A dialect for polynomial arithmetic";

    let description = [{
        Polynomials with i32 coefficients, of a fixed maximum degree.
    }];

    // Which C++ namespace the generated classes are put in.
    let cppNamespace = "::mlir::tutorial::poly10x";
}

#endif // LIB_DIALECT_POLY10X_POLY10XDIALECT_TD_
