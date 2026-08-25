# Dialect generation produces two files rather than one:
#   -gen-dialect-decls -> Poly10xDialect.h.inc  (the class declaration)
#   -gen-dialect-defs  -> Poly10xDialect.cpp.inc (the method bodies)
# -dialect=poly10x tells the generator which dialect in the .td to emit.
set(LLVM_TARGET_DEFINITIONS Poly10xDialect.td)
mlir_tablegen(Poly10xDialect.h.inc -gen-dialect-decls -dialect=poly10x)
mlir_tablegen(Poly10xDialect.cpp.inc -gen-dialect-defs -dialect=poly10x)
add_public_tablegen_target(TutorialPoly10xDialectIncGen)

add_library(MLIRPoly10x Poly10xDialect.cpp)

add_dependencies(MLIRPoly10x TutorialPoly10xDialectIncGen)

target_link_libraries(MLIRPoly10x
    PUBLIC
    MLIRIR   # the core IR classes: Dialect, MLIRContext, Type, Operation
)
