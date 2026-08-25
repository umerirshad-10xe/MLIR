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
| 2.3 | A real transformation: `x * 8` → repeated addition | `--mul-to-add` | **done** |
| 2.4 | Two patterns cooperating, and pattern *benefit* | (same flag) | **done** |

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
llvm-lit -v build/tests/affine_full_unroll.mlir

# all tests
llvm-lit -v build/tests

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
llvm-lit -v build/tests/affine_full_unroll.mlir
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

**Goal:** rewrite multiplication by a constant into repeated addition.

```
y = x * 8      becomes      a = x + x
                            b = a + a
                            y = b + b
```

Some processors have no multiply instruction, or a very slow one, so a compiler
may prefer a few additions instead.

New flag: `--mul-to-add`.

## Is this a built-in pass?

**No.** MLIR ships nothing that does this, and `--canonicalize` leaves the
multiplication completely alone:

```bash
$ mlir-opt input.mlir --canonicalize
func.func @power_of_two(%arg0: i32) -> i32 {
  %c8_i32 = arith.constant 8 : i32
  %0 = arith.muli %arg0, %c8_i32 : i32     <- unchanged
  return %0 : i32
}
```

That is the right call on MLIR's part. Whether additions beat a multiply
depends entirely on the target processor, so it belongs in a backend, not in a
general-purpose cleanup pass. Which makes it a good exercise: a real
optimisation, small enough to write in one file.

## What abstraction level?

The **`arith` dialect** — `arith.muli`, `arith.addi`, `arith.constant`. That is
the level where integer arithmetic is still recognisable as arithmetic:

| Level | Looks like | Can we match `x * 8` here? |
|-------|-----------|----------------------------|
| `math` | `math.ctlz`, `math.powf` | no, no plain multiply |
| **`arith`** | **`arith.muli %x, %c8`** | **yes — this is our level** |
| `llvm` | `llvm.mul` | too late, we would be duplicating LLVM's own work |

The pass is anchored on `func::FuncOp`, the same as steps 2.1 and 2.2.

## Files

| File | What it contains |
|------|------------------|
| `lib/Transform/Arith/MulToAdd.h` | The pass class |
| `lib/Transform/Arith/MulToAdd.cpp` | Both rewrite rules and the pass body |
| `lib/Transform/Arith/CMakeLists.txt` | Builds them into a library |
| `lib/Transform/CMakeLists.txt` | Adds the `Arith` subdirectory |
| `tools/tutorial-opt.cpp` | Registers the pass |
| `tools/CMakeLists.txt` | Links the library |
| `tests/mul_to_add.mlir` | The test |

## Rule 1 — PowerOfTwoExpand

When the constant is a power of two, split the multiplication in half:

```
x * 8   ->   (x * 4) + (x * 4)
```

```cpp
struct PowerOfTwoExpand : public OpRewritePattern<MulIOp> {
    PowerOfTwoExpand(MLIRContext *context)
        : OpRewritePattern<MulIOp>(context, /*benefit=*/2) {}

    LogicalResult matchAndRewrite(MulIOp op,
                                  PatternRewriter &rewriter) const override {
        Value lhs = op.getOperand(0);
        Value rhs = op.getOperand(1);

        auto rhsDefiningOp = rhs.getDefiningOp<arith::ConstantIntOp>();
        if (!rhsDefiningOp)
            return failure();

        int64_t value = rhsDefiningOp.value();

        bool isPowerOfTwo = value >= 2 && (value & (value - 1)) == 0;
        if (!isPowerOfTwo)
            return failure();

        ConstantOp half = rewriter.create<ConstantOp>(
            rhsDefiningOp.getLoc(),
            rewriter.getIntegerAttr(rhs.getType(), value / 2));
        MulIOp halfProduct = rewriter.create<MulIOp>(op.getLoc(), lhs, half);
        AddIOp sum =
            rewriter.create<AddIOp>(op.getLoc(), halfProduct, halfProduct);

        rewriter.replaceOp(op, sum);
        return success();
    }
};
```

Line by line:

- **`op.getOperand(0)` / `getOperand(1)`** — the two things being multiplied.

- **`rhs.getDefiningOp<arith::ConstantIntOp>()`** — *which operation produced
  this value?* Returns null if the value is a function argument or comes from
  some other kind of operation. This is how you ask "is this a constant?" in
  MLIR. Returning `failure()` when it is null means "this rule does not apply
  here" — not an error.

- **Why only check the right side?** MLIR's own canonicalization already moves
  constants to the right of commutative operations, so `8 * x` has become
  `x * 8` before we ever see it. One less case to handle.

- **`(value & (value - 1)) == 0`** — the standard power-of-two test. A power of
  two has exactly one bit set, and subtracting 1 flips that bit and sets every
  bit below it, so the AND is zero.

- **`value >= 2`** — a guard the tutorial does not have. Without it, `x * 1`
  would expand to `(x * 0) + (x * 0)`, and `x * 0` would expand forever. See
  "Termination" below.

- **`rewriter.create<...>`** — build new operations. They are inserted just
  before the one being replaced. Never use plain constructors inside a pattern;
  the rewriter must know what you did.

- **`rewriter.replaceOp(op, sum)`** — point everything that used the
  multiplication at the sum instead, and delete the multiplication.

Notice what is **not** here: no loop, no recursion, no cleanup of the old
constant. Applying the rule repeatedly is the engine's job, and the leftover
`arith.constant 8` that nothing uses any more is removed automatically.

## Termination: why halving stops

Follow `x * 8`:

```
x * 8  ->  (x*4) + (x*4)
x * 4  ->  (x*2) + (x*2)
x * 2  ->  (x*1) + (x*1)
x * 1  ->  x                 <- folded away by MLIR, not by us
```

The last step is the important one. `arith.muli` knows that multiplying by 1 is
the identity, and the greedy driver folds it. Once no `arith.muli` remains, no
pattern matches and the driver stops.

The `value >= 2` guard makes this safe rather than lucky. Without it, whether
the pass terminates would depend on the driver folding `x * 1` *before* our
pattern got a chance to expand it into `x * 0 + x * 0`. Relying on that
ordering is exactly the kind of thing that works today and hangs after an LLVM
upgrade.

# Step 2.4 — Two patterns, and pattern benefit

`x * 9` is not a power of two, so rule 1 does not apply and the multiplication
survives untouched. A second rule fixes that.

## Rule 2 — PeelFromMul

Peel one copy off, so the remainder has a chance of being a power of two:

```
x * 9   ->   (x * 8) + x
```

```cpp
struct PeelFromMul : public OpRewritePattern<MulIOp> {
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
        if (value < 2)
            return failure();

        ConstantOp lessOne = rewriter.create<ConstantOp>(
            rhsDefiningOp.getLoc(),
            rewriter.getIntegerAttr(rhs.getType(), value - 1));
        MulIOp smallerProduct =
            rewriter.create<MulIOp>(op.getLoc(), lhs, lessOne);
        AddIOp sum = rewriter.create<AddIOp>(op.getLoc(), smallerProduct, lhs);

        rewriter.replaceOp(op, sum);
        return success();
    }
};
```

Note there is **no power-of-two check** in this rule. It does not need one —
see below.

## What benefit actually does

Both rules match the same operation, `arith.muli`. When two patterns can apply,
the engine tries the one with the **higher benefit first**.

```cpp
PowerOfTwoExpand : benefit = 2      <- tried first
PeelFromMul      : benefit = 1      <- fallback
```

This buys two things:

**1. Better output.** Halving is exponential progress; peeling is linear.

**2. An invariant that removes a check.** By the time `PeelFromMul` runs, we
know `PowerOfTwoExpand` was already tried and declined, so the constant cannot
be a power of two. `PeelFromMul` never has to test for it.

That is not a small stylistic point. Try swapping the two numbers, rebuild, and
run `x * 8`:

| Benefits | Result for `x * 8` |
|----------|--------------------|
| PowerOfTwoExpand 2, PeelFromMul 1 | **3 additions** |
| PowerOfTwoExpand 1, PeelFromMul 2 | **7 additions** |

With peeling preferred, `x*8` becomes `x*7 + x`, then `x*6 + x + x`, and so on
all the way down — seven additions instead of three, for the same input.

## How the two rules cooperate

`x * 9`, step by step:

```
x * 9    rule 1 declines (9 is not a power of two)
         rule 2 applies:  (x*8) + x
x * 8    rule 1 applies:  (x*4) + (x*4)
x * 4    rule 1 applies:  (x*2) + (x*2)
x * 2    rule 1 applies:  (x*1) + (x*1)
x * 1    folded away to x
```

Result: four additions. Neither rule knows the other exists. They only
cooperate because the engine keeps applying whatever matches until nothing
does. **That is the real argument for patterns over the manual walk of step
2.1** — adding a new rule means adding a `patterns.add<...>` line, not
rewriting a traversal.

```cpp
void MulToAddPass::runOnOperation() {
    RewritePatternSet patterns(&getContext());
    patterns.add<PowerOfTwoExpand>(&getContext());
    patterns.add<PeelFromMul>(&getContext());

    (void)applyPatternsGreedily(getOperation(), std::move(patterns));
}
```

## Running it

```bash
cmake --build build
./build/tools/tutorial-opt tests/mul_to_add.mlir --mul-to-add
```

Verified behaviour across the interesting inputs:

| Input | Output | Why |
|-------|--------|-----|
| `x * 8` | 3 additions | halved three times |
| `x * 9` | 4 additions | peel once, then halve |
| `x * 7` | 5 additions | peel to 6, 5, 4, then halve |
| `x * 1` | `return x` | folded, no operations at all |
| `x * 0` | `return 0` | folded to a constant |
| `x * y` | unchanged | no constant, so no rule applies |

## The test

`tests/mul_to_add.mlir` checks all three interesting shapes. The
power-of-two case:

```mlir
// CHECK-LABEL: func.func @power_of_two(
// CHECK-SAME:    %[[ARG:.*]]: i32
// CHECK-SAME:  ) -> i32 {
// CHECK-NOT:     arith.muli
// CHECK:         %[[SUM_0:.*]] = arith.addi %[[ARG]], %[[ARG]]
// CHECK:         %[[SUM_1:.*]] = arith.addi %[[SUM_0]], %[[SUM_0]]
// CHECK:         %[[SUM_2:.*]] = arith.addi %[[SUM_1]], %[[SUM_1]]
// CHECK:         return %[[SUM_2]] : i32
func.func @power_of_two(%arg: i32) -> i32 {
  %0 = arith.constant 8 : i32
  %1 = arith.muli %arg, %0 : i32
  func.return %1 : i32
}
```

The captures are doing real work here. `%[[SUM_0]]` is defined on one line and
required on the next, so the test asserts the additions are **chained** — each
one consuming the previous result. A test that only counted `arith.addi` lines
would pass even if the pass wired them up wrongly.

`CHECK-NOT: arith.muli` asserts every multiplication is gone.

The third case, `@two_variables`, checks the pass leaves things alone when
there is no constant — just as important as checking it fires.

```bash
llvm-lit -v build/tests/mul_to_add.mlir
```

## Dependencies

```
MulToAdd ──links──> MLIRArithDialect   arith.muli, arith.addi, arith.constant
                    MLIRFuncDialect    func.func
                    MLIRPass           PassWrapper
                    MLIRTransformUtils applyPatternsGreedily()
```

Same shape as `AffineFullUnroll`, with the arith dialect swapped in for affine.

## Check yourself

- Why does `PeelFromMul` not need a power-of-two check?
- What stops `PowerOfTwoExpand` from halving forever?
- Nothing in our code deletes the original `arith.constant 8`. Why does it not
  appear in the output?
- Rule 2 turns `x * 9` into `(x * 8) + x`, creating a *new* multiplication.
  Why is that not an infinite loop?

## Assignment 2 complete

All four steps done. What you have now:

| Flag | Technique |
|------|-----------|
| `--affine-full-unroll` | manual walk |
| `--affine-full-unroll-rewrite` | one rewrite pattern |
| `--mul-to-add` | two rewrite patterns with benefit ordering |

Next up is TableGen, which removes the boilerplate from the pass classes you
have been writing by hand.
