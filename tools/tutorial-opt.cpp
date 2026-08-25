#include "mlir/IR/DialectRegistry.h"
#include "mlir/InitAllDialects.h"
#include "mlir/InitAllPasses.h"
#include "mlir/Pass/PassRegistry.h"
#include "mlir/Tools/mlir-opt/MlirOptMain.h"

#include "lib/Dialect/Poly10x/Poly10xDialect.h"
#include "lib/Transform/Affine/Passes.h"
#include "lib/Transform/Arith/Passes.h"

int main(int argc, char **argv) {
    // A registry is the list of dialects this tool knows how to parse.
    mlir::DialectRegistry registry;

    // Register every dialect that ships with MLIR (func, arith, affine, scf, ...).
    mlir::registerAllDialects(registry);

    // Our own dialect. insert<>() adds it to the list of dialects this tool
    // knows how to parse and print.
    registry.insert<mlir::tutorial::poly10x::Poly10xDialect>();

    // Register every pass that ships with MLIR, so we can use built-in passes
    // such as --convert-math-to-funcs from the command line.
    mlir::registerAllPasses();

    // Our own passes. Each one adds its own command-line flag.
    mlir::tutorial::registerAffinePasses();
    mlir::tutorial::registerArithPasses();

    // MlirOptMain does the rest: parse the command line, read the input file,
    // run the requested passes, and print the result.
    return mlir::asMainReturnCode(
        mlir::MlirOptMain(argc, argv, "Tutorial Pass Driver", registry));
}
