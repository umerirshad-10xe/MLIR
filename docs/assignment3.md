# Assignment 3 — TableGen for passes

Tutorial:
[Using Tablegen for Passes](https://www.jeremykun.com/2023/08/10/mlir-using-tablegen-for-passes/)

No new functionality in this assignment. We take the three passes from
assignment 2 and let MLIR generate their boilerplate, one pass at a time.

## What problem this solves

Look at what we wrote by hand for each pass:

```cpp
class MulToAddPass
    : public PassWrapper<MulToAddPass, OperationPass<mlir::func::FuncOp>> {
  public:
    StringRef getArgument() const final { return "mul-to-add"; }
    StringRef getDescription() const final { return "Rewrite multiplication..."; }
    void runOnOperation() override;
};
```

Only the last line is really *our* pass. The rest is a form being filled in:
what is your flag, what is your help text, what do you run on. MLIR can
generate all of it from a much shorter description.

**TableGen** is that generator. You describe the pass in a small file, and
`mlir-tblgen` writes the C++ at build time.

## The plan

| Step | What gets converted | Status |
|------|---------------------|--------|
| 3.1 | `AffineFullUnroll` — the mechanics, one pass | **done** |
| 3.2 | `AffineFullUnrollPatternRewrite` — adding a second pass | **done** |
| 3.3 | `MulToAdd` — a second directory, second generator | **done** |

---

# Step 3.1 — Convert one pass

## The description file

`lib/Transform/Affine/Passes.td`

```tablegen
include "mlir/Pass/PassBase.td"

def AffineFullUnroll : Pass<"affine-full-unroll", "func::FuncOp"> {
    let summary = "Fully unroll all affine loops";
    let description = [{
        Replaces every affine.for loop with its body repeated once per
        iteration, so no loop remains.
    }];
    let dependentDialects = ["mlir::affine::AffineDialect"];
}
```

This is not C++. It is TableGen, a small language for filling in forms:

| Written | Means |
|---------|-------|
| `def AffineFullUnroll` | generate a class named `AffineFullUnrollBase` |
| `Pass<"affine-full-unroll", ...>` | the command-line flag |
| `..., "func::FuncOp">` | run once per function |
| `summary` | the one-line `--help` text |
| `description` | longer documentation |
| `dependentDialects` | load this dialect before running |

`def` means "generate code for this". (TableGen also has `class`, which is for
templating only and generates nothing.)

**The second argument to `Pass<>` matters.** Leaving it out generates
`OperationPass<>` — a pass that runs on any operation — and then
`getOperation()` returns `Operation *`, so `.walk` must become `->walk`. We saw
exactly this in step 2.2. Naming `"func::FuncOp"` keeps the behaviour we
already had, so this stays a pure refactor.

## Wiring the generator into the build

`lib/Transform/Affine/CMakeLists.txt`

```cmake
set(LLVM_TARGET_DEFINITIONS Passes.td)
mlir_tablegen(Passes.h.inc -gen-pass-decls -name Affine)
add_public_tablegen_target(TutorialAffinePassesIncGen)

add_library(AffineFullUnroll AffineFullUnroll.cpp)
add_dependencies(AffineFullUnroll TutorialAffinePassesIncGen)
```

Line by line:

- **`set(LLVM_TARGET_DEFINITIONS Passes.td)`** — the input file. An odd way to
  pass an argument, but it is how LLVM's CMake helpers work.
- **`mlir_tablegen(Passes.h.inc -gen-pass-decls -name Affine)`** — run
  `mlir-tblgen` with the pass-declarations generator and write `Passes.h.inc`.
  **`-name Affine`** is where the name `registerAffinePasses()` comes from;
  change it to `Foo` and you get `registerFooPasses()`.
- **`add_public_tablegen_target(...)`** — wrap the generation in a named build
  target.
- **`add_dependencies(AffineFullUnroll TutorialAffinePassesIncGen)`** —
  generate the file *before* compiling anything that includes it. Without this
  the build fails intermittently, depending on which job the scheduler runs
  first.

Two lines were also needed in the top-level `CMakeLists.txt`:

```cmake
include(TableGen)                           # provides mlir_tablegen()
include_directories(${PROJECT_BINARY_DIR})  # so #include ".../Passes.h.inc" resolves
```

The generated file lands in `build/`, not in the source tree — it is a build
artifact, like a `.o` file, and is never committed.

## What got generated

```bash
cmake --build build --target TutorialAffinePassesIncGen
less build/lib/Transform/Affine/Passes.h.inc
```

Every string from the `.td` reappears, wrapped in the C++ MLIR requires:

```cpp
template <typename DerivedT>
class AffineFullUnrollBase : public ::mlir::OperationPass<func::FuncOp> {
  ::llvm::StringRef getArgument() const override { return "affine-full-unroll"; }
  ::llvm::StringRef getName() const override { return "AffineFullUnroll"; }
  ::llvm::StringRef getDescription() const override { return R"PD(Fully unroll all affine loops)PD"; }
  void getDependentDialects(::mlir::DialectRegistry &registry) const override {
    registry.insert<mlir::affine::AffineDialect>();
  }
  std::unique_ptr<::mlir::Pass> clonePass() const override { ... }
};
```

About 80 lines, from a 7-line description. **You never edit this file** — it is
rewritten from `Passes.td` on every build.

## The three sections, and the #define trick

`Passes.h.inc` is one file holding **three separate chapters**, each wrapped in
an `#ifdef`. You choose a chapter by `#define`-ing its macro before the
`#include`:

```cpp
#ifdef GEN_PASS_DECL_AFFINEFULLUNROLL      <- chapter 1: the declaration
std::unique_ptr<::mlir::Pass> createAffineFullUnroll();
#undef GEN_PASS_DECL_AFFINEFULLUNROLL
#endif

#ifdef GEN_PASS_DEF_AFFINEFULLUNROLL       <- chapter 2: the base class
template <typename DerivedT> class AffineFullUnrollBase ... { ...80 lines... };
#undef GEN_PASS_DEF_AFFINEFULLUNROLL
#endif

#ifdef GEN_PASS_REGISTRATION               <- chapter 3: the register functions
inline void registerAffineFullUnroll() { ... }
inline void registerAffinePasses() { ... }
#undef GEN_PASS_REGISTRATION
#endif
```

Remember `#include` is literally copy-paste. Defining
`GEN_PASS_DECL_AFFINEFULLUNROLL` before including means "paste me chapter 1
only" — the other chapters are switched off and vanish.

The `#undef` at the end of each chapter turns the macro back off, which is why
the same file can be included three times in three places without conflict.

Three files, three chapters:

| File | Defines | Gets |
|------|---------|------|
| `AffineFullUnroll.h` | `GEN_PASS_DECL_...` | the declaration |
| `AffineFullUnroll.cpp` | `GEN_PASS_DEF_...` | the base class to inherit |
| `Passes.h` | `GEN_PASS_REGISTRATION` | `registerAffinePasses()` |

## The header

```cpp
#define GEN_PASS_DECL_AFFINEFULLUNROLL
#include "lib/Transform/Affine/Passes.h.inc"
```

That is the entire replacement for the hand-written class.

## The source

```cpp
#define GEN_PASS_DEF_AFFINEFULLUNROLL
#include "lib/Transform/Affine/Passes.h.inc"

struct AffineFullUnroll : impl::AffineFullUnrollBase<AffineFullUnroll> {
    using AffineFullUnrollBase::AffineFullUnrollBase;

    void runOnOperation() override {
        getOperation().walk([&](AffineForOp op) {
            if (failed(loopUnrollFull(op))) {
                op.emitError("unrolling failed");
                signalPassFailure();
            }
        });
    }
};
```

- The class is now named `AffineFullUnroll`, matching the `def` in the `.td`.
- **`impl::AffineFullUnrollBase<AffineFullUnroll>`** — the generated base is a
  template taking our own class as its parameter. Same idea as `PassWrapper`
  before: it lets the base construct and clone *our* type.
- **`using AffineFullUnrollBase::AffineFullUnrollBase;`** — reuse the generated
  constructors.
- `runOnOperation()` is unchanged, and is now the only thing we write.

## The aggregator header

`lib/Transform/Affine/Passes.h`

```cpp
#include "lib/Transform/Affine/AffineFullUnroll.h"

namespace mlir {
namespace tutorial {

#define GEN_PASS_REGISTRATION
#include "lib/Transform/Affine/Passes.h.inc"

} }
```

This gives `registerAffinePasses()`, and `tools/tutorial-opt.cpp` becomes:

```cpp
mlir::tutorial::registerAffinePasses();     // was: PassRegistration<AffineFullUnrollPass>()
```

---

# Step 3.2 — Add a second pass

This step is where the work pays off. Converting
`AffineFullUnrollPatternRewrite` means adding one `def` to the **same**
`Passes.td`:

```tablegen
def AffineFullUnrollPatternRewrite
        : Pass<"affine-full-unroll-rewrite", "func::FuncOp"> {
    let summary = "Fully unroll all affine loops, using rewrite patterns";
    let description = [{ ... }];
    let dependentDialects = ["mlir::affine::AffineDialect"];
}
```

and inheriting from the generated base in the `.cpp`:

```cpp
struct AffineFullUnrollPatternRewrite
    : impl::AffineFullUnrollPatternRewriteBase<AffineFullUnrollPatternRewrite> {
    using AffineFullUnrollPatternRewriteBase::AffineFullUnrollPatternRewriteBase;

    void runOnOperation() override { ... }   // unchanged
};
```

**`CMakeLists.txt` does not change. `Passes.h` does not change.
`tutorial-opt.cpp` does not change** — in fact its `PassRegistration` line for
this pass was *deleted*, and the flag still works:

```bash
$ ./build/tools/tutorial-opt --help | grep affine-full-unroll-rewrite
--affine-full-unroll-rewrite  -  Fully unroll all affine loops, using rewrite patterns
```

`registerAffinePasses()` picked it up automatically, because TableGen
regenerated it to call both passes. That is the real argument for TableGen:
adding a pass becomes a local edit instead of a change in four files.

## Two shortcuts, and one that does not exist

With more than one pass, naming each macro gets tedious. In the header there
is a bare form that covers all of them:

```cpp
#define GEN_PASS_DECL          // declares every pass in Passes.td
#include "lib/Transform/Affine/Passes.h.inc"
```

**There is no bare `GEN_PASS_DEF`.** Each pass must be named:

```cpp
#define GEN_PASS_DEF_AFFINEFULLUNROLL
#define GEN_PASS_DEF_AFFINEFULLUNROLLPATTERNREWRITE
#include "lib/Transform/Affine/Passes.h.inc"
```

Writing `#define GEN_PASS_DEF` instead fails with a confusing error:

```
error: expected template-name before '<' token
```

which is the compiler saying `impl::AffineFullUnrollBase` was never defined,
because no chapter was switched on. One `#include` is still enough — the file
is pasted once, and both `#ifdef` blocks are true.

**Note the macro spelling.** `def AffineFullUnrollPatternRewrite` becomes
`GEN_PASS_DEF_AFFINEFULLUNROLLPATTERNREWRITE` — uppercase, no separators. If
you get it wrong, nothing is generated and you get the error above.

---

# Step 3.3 — A second directory

`MulToAdd` lives in `lib/Transform/Arith/`, so it gets its own `Passes.td`,
its own generated file, and its own aggregate registration function.

`lib/Transform/Arith/Passes.td`

```tablegen
def MulToAdd : Pass<"mul-to-add", "func::FuncOp"> {
    let summary = "Rewrite multiplication by a constant into repeated addition";
    let description = [{ ... }];
    let dependentDialects = ["mlir::arith::ArithDialect"];
}
```

`lib/Transform/Arith/CMakeLists.txt` — the same four lines with the names
changed:

```cmake
set(LLVM_TARGET_DEFINITIONS Passes.td)
mlir_tablegen(Passes.h.inc -gen-pass-decls -name Arith)   # <- Arith, not Affine
add_public_tablegen_target(TutorialArithPassesIncGen)

add_library(MulToAdd MulToAdd.cpp)
add_dependencies(MulToAdd TutorialArithPassesIncGen)
```

`-name Arith` gives `registerArithPasses()`. The two directories are completely
independent: separate `.td` files, separate generated headers, separate
register functions.

`tools/tutorial-opt.cpp` ends up as:

```cpp
mlir::tutorial::registerAffinePasses();
mlir::tutorial::registerArithPasses();
```

Two lines for three passes — and it will stay two lines however many passes we
add to those directories.

## Before and after

`tools/tutorial-opt.cpp`, the "our passes" section:

```cpp
// assignment 2
mlir::PassRegistration<mlir::tutorial::AffineFullUnrollPass>();
mlir::PassRegistration<mlir::tutorial::AffineFullUnrollPassAsPatternRewrite>();
mlir::PassRegistration<mlir::tutorial::MulToAddPass>();

// assignment 3
mlir::tutorial::registerAffinePasses();
mlir::tutorial::registerArithPasses();
```

Per pass:

| | Before | After |
|---|---|---|
| Flag name | hand-written `getArgument()` | `Pass<"flag">` in `.td` |
| Help text | hand-written `getDescription()` | `summary` in `.td` |
| Base class | `PassWrapper<...>` written out | generated |
| Dialect loading | not handled at all | `dependentDialects` in `.td` |
| Registration | one line per pass in `main` | one line per *directory* |
| Documentation | none | generated from `description` |

`dependentDialects` is a genuine gain, not just less typing. Our hand-written
passes never declared the dialects they create operations in; they worked only
because `tutorial-opt` calls `registerAllDialects()`. In a smaller binary they
would have failed.

## Running it

```bash
cmake --build build
./build/tools/tutorial-opt --help | grep -E "affine-full-unroll|mul-to-add"
```

All three flags, unchanged behaviour:

```
--affine-full-unroll          -  Fully unroll all affine loops
--affine-full-unroll-rewrite  -  Fully unroll all affine loops, using rewrite patterns
--mul-to-add                  -  Rewrite multiplication by a constant into repeated addition
```

The tests from assignment 2 pass untouched, which is the point of a refactor:

```bash
llvm-lit -v build/tests     # 4/4
```

To see what changed under the hood:

```bash
# the generated code
less build/lib/Transform/Affine/Passes.h.inc

# just the generated register functions
grep -A4 "inline void registerAffinePasses" build/lib/Transform/Affine/Passes.h.inc
```

## Dependencies

```
tutorial-opt ──links──> AffineFullUnroll ──depends──> TutorialAffinePassesIncGen
                        MulToAdd         ──depends──> TutorialArithPassesIncGen
```

The `add_dependencies` lines are the only new kind of edge: they are build
*ordering*, not linking. Nothing links against a TableGen target; it just has
to have run first.

## Also fixed here

The build was emitting deprecation warnings from assignment 2:

```
warning: 'OpBuilder::create' is deprecated: Use OpTy::create instead
```

Recent MLIR moved from `rewriter.create<ConstantOp>(loc, ...)` to
`ConstantOp::create(rewriter, loc, ...)`. Updated in `MulToAdd.cpp`; the build
is now warning-free and the output is unchanged.