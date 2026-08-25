# Assignment 2 — Writing our first pass

Tutorial:
[Writing Our First Pass](https://www.jeremykun.com/2023/08/10/mlir-writing-our-first-pass/)

This is the first assignment with C++ in it. We write passes ourselves instead
of using ones MLIR ships with.

## The plan

Four steps. Each one is small and builds on the last. Do not move to the next
until the current one makes sense.

| Step | What it teaches | New flag | Status |
|------|-----------------|----------|--------|
| 2.1 | A pass that walks the IR by hand | `--affine-full-unroll` | **done** |
| 2.2 | The same result written as a rewrite pattern | `--affine-full-unroll-rewrite` | not started |
| 2.3 | A real transformation: `x * 8` → repeated addition | `--mul-to-add` | not started |
| 2.4 | Two patterns cooperating, and pattern *benefit* | (same flag) | not started |

Steps 2.1 and 2.2 produce identical output by two different techniques — that
is the point of doing both. Steps 2.3 and 2.4 then use the better technique on
a problem worth solving.

No TableGen in this assignment. Everything is hand-written C++.

---

# Step 2.1 — A pass that walks the IR

**Goal:** replace every `affine.for` loop with its body repeated once per
iteration, so no loop remains.

```mlir
affine.for %i = 0 to 3 {          becomes      "op"(%c0)
  "op"(%i)                          ────>      "op"(%c1)
}                                              "op"(%c2)
```

## Files

| File | What it contains |
|------|------------------|
| `lib/Transform/Affine/AffineFullUnroll.h` | The pass class: its name, its flag, its help text |
| `lib/Transform/Affine/AffineFullUnroll.cpp` | The transformation itself |
| `lib/Transform/Affine/CMakeLists.txt` | Builds those into a library |
| `lib/Transform/CMakeLists.txt` | Adds the `Affine` subdirectory |
| `lib/CMakeLists.txt` | Adds the `Transform` subdirectory |
| `tools/tutorial-opt.cpp` | Registers the pass so the flag exists |
| `tools/CMakeLists.txt` | Links the new library into the binary |
| `tests/affine_full_unroll.mlir` | The test |

## The header — what the pass *is*

`lib/Transform/Affine/AffineFullUnroll.h`

```cpp
class AffineFullUnrollPass
    : public PassWrapper<AffineFullUnrollPass,
                         OperationPass<mlir::func::FuncOp>> {
  public:
    StringRef getArgument() const final { return "affine-full-unroll"; }

    StringRef getDescription() const final {
        return "Fully unroll all affine loops";
    }

    void runOnOperation() override;
};
```

MLIR requires a pass to answer several questions about itself: what is your
name, what is your flag, how do I copy you, what dialects do you need.
**`PassWrapper` answers almost all of them.** We supply only the three things
that are actually specific to our pass.

Its two template arguments:

1. **`AffineFullUnrollPass`** — this class itself. It looks circular, but it
   lets the base class write "make a copy of the derived type" without knowing
   our class name in advance.
2. **`OperationPass<mlir::func::FuncOp>`** — what the pass runs on. This says
   "run me once per function". MLIR calls `runOnOperation()` for each
   `func.func` in the file.

`getArgument()` is where `--affine-full-unroll` comes from. `getDescription()`
is the text `--help` prints. `final` means no subclass may change them;
`override` means "this replaces a method from the base class" and makes the
compiler catch typos in the signature.

## The source — what the pass *does*

`lib/Transform/Affine/AffineFullUnroll.cpp`

```cpp
using mlir::affine::AffineForOp;
using mlir::affine::loopUnrollFull;

void AffineFullUnrollPass::runOnOperation() {
    getOperation().walk([&](AffineForOp op) {
        if (failed(loopUnrollFull(op))) {
            op.emitError("unrolling failed");
            signalPassFailure();
        }
    });
}
```

Five things happen in five lines:

- **`getOperation()`** returns the function this pass was handed. Because the
  header said `OperationPass<func::FuncOp>`, its type is `func::FuncOp` — a
  value, so we use `.` and not `->`.

- **`.walk(...)`** visits every operation nested inside, recursively.

- **`[&](AffineForOp op) { ... }`** is a *lambda*: an anonymous function
  written inline. `[&]` means it may use variables from the surrounding scope.
  **The parameter type is the filter** — because it takes an `AffineForOp`,
  `walk` calls it only for `affine.for` operations and skips everything else.
  You do not write an `if` to check the type.

- **`loopUnrollFull(op)`** is a utility MLIR already provides. It does the real
  work. Our pass only finds the loops and calls it. Most passes look like
  this: locate the interesting operations, delegate.

- **`failed(...)` / `signalPassFailure()`** — MLIR does not use C++ exceptions.
  Functions return a `LogicalResult` which you test with `failed()`, and a pass
  reports a problem by calling `signalPassFailure()` rather than throwing.

## Registering it

Two lines in `tools/tutorial-opt.cpp`:

```cpp
#include "lib/Transform/Affine/AffineFullUnroll.h"
...
mlir::PassRegistration<mlir::tutorial::AffineFullUnrollPass>();
```

`PassRegistration` is what turns the class into a command-line flag. It asks
the class for `getArgument()` and adds that string to the list of flags the
binary accepts. Without this line the pass compiles but `--affine-full-unroll`
is rejected as an unknown argument.

## Building it

`lib/Transform/Affine/CMakeLists.txt`

```cmake
add_library(AffineFullUnroll AffineFullUnroll.cpp)

target_link_libraries(AffineFullUnroll
    PUBLIC
    MLIRAffineDialect  # the affine.for operation
    MLIRAffineUtils    # loopUnrollFull()
    MLIRFuncDialect    # func.func, the operation this pass runs on
    MLIRPass           # PassWrapper
)
```

Two statements. `add_library` compiles the `.cpp` into
`libAffineFullUnroll.a`; `target_link_libraries` names the prebuilt MLIR
libraries it uses. Each comment says which piece of our code needs that
library.

For CMake to reach this file, each level adds the next:

```cmake
# lib/CMakeLists.txt
add_subdirectory(Transform)

# lib/Transform/CMakeLists.txt
add_subdirectory(Affine)
```

And `tools/CMakeLists.txt` links the result into the binary:

```cmake
target_link_libraries(tutorial-opt
    PRIVATE
    AffineFullUnroll         # our --affine-full-unroll pass
    MLIROptLib
    MLIRRegisterAllDialects
    MLIRRegisterAllPasses
)
```

> Adding a source file means CMake must reconfigure. `cmake --build build`
> notices the changed `CMakeLists.txt` and does it automatically.

## Running it

```bash
cmake --build build

# is the flag there?
./build/tools/tutorial-opt --help | grep affine-full-unroll

# run the pass
./build/tools/tutorial-opt tests/affine_full_unroll.mlir --affine-full-unroll
```

Output, with the loop gone:

```mlir
func.func @test_single_nested_loop(%arg0: memref<4xi32>) -> i32 {
  %c0 = arith.constant 0 : index
  %c0_i32 = arith.constant 0 : i32
  %0 = affine.load %arg0[%c0] : memref<4xi32>
  %1 = arith.addi %c0_i32, %0 : i32
  %2 = affine.apply #map(%c0)
  %3 = affine.load %arg0[%2] : memref<4xi32>
  %4 = arith.addi %1, %3 : i32
  ...
  return %10 : i32
}
```

Four loads and four additions where there used to be one loop.

## The test

`tests/affine_full_unroll.mlir`

```mlir
// RUN: tutorial-opt %s --affine-full-unroll > %t
// RUN: FileCheck %s < %t

// CHECK-LABEL: func.func @test_single_nested_loop
func.func @test_single_nested_loop(%buffer: memref<4xi32>) -> (i32) {
  %sum_0 = arith.constant 0 : i32
  // CHECK-NOT: affine.for
  %sum = affine.for %i = 0 to 4 iter_args(%sum_iter = %sum_0) -> i32 {
    %t = affine.load %buffer[%i] : memref<4xi32>
    %sum_next = arith.addi %sum_iter, %t : i32
    affine.yield %sum_next : i32
  }
  return %sum : i32
}
```

The whole assertion is `CHECK-NOT: affine.for` — after the pass, no loop
appears in the output. `CHECK-LABEL` scopes that check to this one function.

```bash
LIT=~/riscv/riscv-llvm/build/bin/llvm-lit
$LIT -v build/tests/affine_full_unroll.mlir   # this test
$LIT -v build/tests                           # all tests
cmake --build build --target check-mlir       # all tests, via the build system
```

To prove the test really checks something, comment out the
`mlir::PassRegistration<...>` line, rebuild, and run it — it should fail.

## Dependencies

```
tests/affine_full_unroll.mlir
        │ needs
        ▼
   tutorial-opt ──links──> AffineFullUnroll ──links──> MLIRAffineDialect
                    │                                  MLIRAffineUtils
                    │                                  MLIRFuncDialect
                    │                                  MLIRPass
                    └──links──> MLIROptLib
                                MLIRRegisterAllDialects
                                MLIRRegisterAllPasses
        │ needs
        ▼
   FileCheck  (from LLVM)
```

`tutorial-opt` is listed in `MLIR_TUTORIAL_TEST_DEPENDS` in
`tests/CMakeLists.txt`, so `check-mlir` rebuilds it before running any test.

---

# Step 2.2 — The same pass as a rewrite pattern

Not started. Will add a second flag producing identical output through
`OpRewritePattern` and the greedy rewrite driver, so the two techniques can be
compared side by side.

# Step 2.3 — Multiplication to addition

Not started.

# Step 2.4 — Two patterns, and pattern benefit

Not started.
