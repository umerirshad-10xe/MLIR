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
| 2.2 | The same job written as a rewrite pattern | `--affine-full-unroll-rewrite` | **done** |
| 2.3 | A real transformation: `x * 8` → repeated addition | `--mul-to-add` | not started |
| 2.4 | Two patterns cooperating, and pattern *benefit* | (same flag) | not started |

Steps 2.1 and 2.2 do the same job by two different techniques, and comparing
their output is the point of doing both. Steps 2.3 and 2.4 then use the better
technique on a problem worth solving.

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
# this test
$LLVM_BUILD_DIR/bin/llvm-lit -v build/tests/affine_full_unroll.mlir

# all tests
$LLVM_BUILD_DIR/bin/llvm-lit -v build/tests

# all tests, via the build system
cmake --build build --target check-mlir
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

# Step 2.2 — The same job as a rewrite pattern

**Goal:** unroll the same loops without writing any traversal code. Instead of
searching the function ourselves, we describe *one rule* and let MLIR's rewrite
engine find the loops and apply it.

New flag: `--affine-full-unroll-rewrite`.

## Files

Everything is added to the files from step 2.1 — no new files.

| File | What was added |
|------|----------------|
| `lib/Transform/Affine/AffineFullUnroll.h` | The `AffineFullUnrollPassAsPatternRewrite` class |
| `lib/Transform/Affine/AffineFullUnroll.cpp` | `AffineFullUnrollPattern` and the new `runOnOperation` |
| `lib/Transform/Affine/CMakeLists.txt` | `MLIRTransformUtils` (the rewrite engine) |
| `tools/tutorial-opt.cpp` | A second `PassRegistration` line |
| `tests/affine_full_unroll.mlir` | Two more RUN lines, and a nested-loop test case |

## The pattern

```cpp
struct AffineFullUnrollPattern : public OpRewritePattern<AffineForOp> {
    AffineFullUnrollPattern(MLIRContext *context)
        : OpRewritePattern<AffineForOp>(context, /*benefit=*/1) {}

    LogicalResult matchAndRewrite(AffineForOp op,
                                  PatternRewriter &rewriter) const override {
        return loopUnrollFull(op);
    }
};
```

A **rewrite pattern** is a rule: *when you see this operation, rewrite it like
so*. Compare it to step 2.1:

| | Step 2.1 | Step 2.2 |
|---|---|---|
| Finding the loops | we call `walk` | the engine does it |
| Filtering to `affine.for` | the lambda's parameter type | `OpRewritePattern<AffineForOp>` |
| Doing the work | `loopUnrollFull(op)` | `loopUnrollFull(op)` |
| Repeating until done | we do not | the engine does |

`matchAndRewrite` returns `success()` if it changed something and `failure()`
if the rule did not apply. Here `loopUnrollFull` already returns exactly that,
so we return it directly.

**`benefit=1`** is how desirable this rule is when several rules could apply to
the same operation. Higher benefit runs first. With one pattern it makes no
difference — it matters in step 2.4.

## The pass

```cpp
void AffineFullUnrollPassAsPatternRewrite::runOnOperation() {
    RewritePatternSet patterns(&getContext());
    patterns.add<AffineFullUnrollPattern>(&getContext());

    (void)applyPatternsGreedily(getOperation(), std::move(patterns));
}
```

`applyPatternsGreedily` is the **greedy rewrite driver**. It applies every
pattern to every operation, over and over, until a full sweep changes nothing.
That repeated-until-fixpoint behaviour is what makes the next section work.

`(void)` discards the return value: "no pattern applied" is not an error here.

> The tutorial calls this function `applyPatternsAndFoldGreedily`. Recent LLVM
> shortened the name to `applyPatternsGreedily`. The "AndFold" part still
> happens — see below.

## Question 1: does it handle nested loops?

**Yes**, and so does step 2.1 — but for different reasons.

- **Step 2.1** works because `walk` is recursive: it visits every operation at
  every depth, innermost first.
- **Step 2.2** works because the greedy driver loops to fixpoint: after
  unrolling the outer loop it sees the copies of the inner loop that unrolling
  produced, and unrolls those too.

The test now contains a `test_doubly_nested_loop` case, and
`// CHECK-NOT: affine.for` passes for both flags. No `affine.for` survives:

```bash
./build/tools/tutorial-opt tests/affine_full_unroll.mlir --affine-full-unroll-rewrite \
  | grep -c affine.for      # 0
```

## Question 2: does it work as a module pass?

**Yes — and the pattern version needs no code change at all.**

That was the step 2.1 self-check question: *which line would you change to run
once per module instead of once per function?* The answer is the second
template argument:

```cpp
OperationPass<mlir::func::FuncOp>   ->   OperationPass<>
```

But the two versions react differently to that change:

| | Step 2.1 (walk) | Step 2.2 (pattern) |
|---|---|---|
| `getOperation()` returns | `Operation *` instead of `func::FuncOp` | same |
| `.cpp` change needed | **yes** — `.walk` must become `->walk` | **none** |

Step 2.1 breaks to compile:

```
error: request for member 'walk' in ... which is of pointer type
       'mlir::Operation*' (maybe you meant to use '->' ?)
```

Step 2.2 keeps compiling untouched, because `applyPatternsGreedily` accepts an
`Operation *` just as happily as a `func::FuncOp`, and it descends into
everything nested inside. Switching it to `OperationPass<>` and rerunning
produces byte-identical output.

This is the first concrete argument for patterns: the transformation is
described independently of *where* it runs, so re-scoping the pass is a
one-word change.

## The surprise: the outputs are not the same

Step 2.1 and step 2.2 do the same job, but step 2.2 produces **better** code.

Step 2.1 (`--affine-full-unroll`):

```mlir
#map = affine_map<(d0) -> (d0 + 1)>
#map1 = affine_map<(d0) -> (d0 + 2)>
#map2 = affine_map<(d0) -> (d0 + 3)>
  %c0 = arith.constant 0 : index
  %c0_i32 = arith.constant 0 : i32
  %0 = affine.load %arg0[%c0] : memref<4xi32>
  %1 = arith.addi %c0_i32, %0 : i32      <- adding zero
  %2 = affine.apply #map(%c0)            <- computing 0 + 1
  %3 = affine.load %arg0[%2] : memref<4xi32>
  %4 = arith.addi %1, %3 : i32
  ...                                     4 additions, 3 affine.apply
```

Step 2.2 (`--affine-full-unroll-rewrite`):

```mlir
  %c3 = arith.constant 3 : index
  %c2 = arith.constant 2 : index
  %c1 = arith.constant 1 : index
  %c0 = arith.constant 0 : index
  %0 = affine.load %arg0[%c0] : memref<4xi32>
  %1 = affine.load %arg0[%c1] : memref<4xi32>
  %2 = arith.addi %0, %1 : i32
  ...                                     3 additions, no affine.apply
```

The `affine.apply #map(%c0)` operations became plain constants, the
`affine_map` declarations disappeared, and the pointless `x + 0` was removed.

**Why?** The greedy driver does not only apply *our* pattern. As it works it
also **folds** operations — computes anything with constant inputs at compile
time — and applies each operation's own built-in canonicalization rules. That
is what the old name `applyPatternsAndFoldGreedily` was telling you.

So the trade-off is not "two ways to write the same thing":

| | Step 2.1: manual walk | Step 2.2: rewrite pattern |
|---|---|---|
| Control | exactly what you wrote, nothing more | engine also folds and canonicalizes |
| Traversal | you write it | free |
| Re-scoping the pass | needs a code change | free |
| Composing with other rules | you write the loop | free (step 2.4) |
| When you want it | a one-off, order-sensitive transform | almost always |

Try it yourself:

```bash
./build/tools/tutorial-opt tests/affine_full_unroll.mlir --affine-full-unroll > /tmp/walk.mlir
./build/tools/tutorial-opt tests/affine_full_unroll.mlir --affine-full-unroll-rewrite > /tmp/pat.mlir
diff /tmp/walk.mlir /tmp/pat.mlir
```

## The test

Both passes run against the same CHECK lines, which is how we assert they do
the same job:

```mlir
// RUN: tutorial-opt %s --affine-full-unroll > %t
// RUN: FileCheck %s < %t
//
// RUN: tutorial-opt %s --affine-full-unroll-rewrite > %t2
// RUN: FileCheck %s < %t2
```

`CHECK-NOT: affine.for` is loose enough to pass for both, even though their
output differs in detail. That is deliberate: the test asserts *the loops are
gone*, not *the output is exactly this text*. A test that pinned every line
would break the moment either technique improved.

```bash
$LLVM_BUILD_DIR/bin/llvm-lit -v build/tests/affine_full_unroll.mlir
```

## Dependencies

One library was added, because the rewrite engine lives outside the affine
dialect:

```
AffineFullUnroll ──links──> MLIRAffineDialect   affine.for
                            MLIRAffineUtils     loopUnrollFull()
                            MLIRFuncDialect     func.func
                            MLIRPass            PassWrapper
                            MLIRTransformUtils  applyPatternsGreedily()
```

To find which library defines a symbol you need:

```bash
cd $LLVM_BUILD_DIR/lib
nm -C --defined-only libMLIRTransformUtils.a | grep applyPatternsGreedily
```

## Check yourself before step 2.3

- Where did the filter "only `affine.for`" move to, compared with step 2.1?
- Why does `matchAndRewrite` return `LogicalResult` rather than `void`?
- The greedy driver removed `arith.addi %c0_i32, %0`. Which of our code asked
  for that? (Trick question.)
- What would go wrong if a pattern returned `success()` without changing
  anything?

---

# Step 2.3 — Multiplication to addition

Not started.

# Step 2.4 — Two patterns, and pattern benefit

Not started.
