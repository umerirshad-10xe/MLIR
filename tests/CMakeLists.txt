# Fill in the @VARIABLES@ in lit.site.cfg.py.in and write the result into
# build/tests/lit.site.cfg.py. That generated file is what lit actually loads.
configure_lit_site_cfg(
    ${CMAKE_CURRENT_SOURCE_DIR}/lit.site.cfg.py.in
    ${CMAKE_CURRENT_BINARY_DIR}/lit.site.cfg.py
    MAIN_CONFIG
    ${CMAKE_CURRENT_SOURCE_DIR}/lit.cfg.py
)

# Programs that must be built before the tests can run.
set(MLIR_TUTORIAL_TEST_DEPENDS
    FileCheck
    mlir-opt
    mlir-runner    # JIT-executes lowered MLIR so tests can check real values
    tutorial-opt
)

# Creates the "check-mlir" build target, which runs every test in tests/.
add_lit_testsuite(check-mlir "Running the MLIR tutorial regression tests"
    ${CMAKE_CURRENT_BINARY_DIR}
    DEPENDS ${MLIR_TUTORIAL_TEST_DEPENDS}
)
