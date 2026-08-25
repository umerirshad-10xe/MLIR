# Assignment 1 — Running and testing a lowering

Tutorial:
[Running and Testing a Lowering](https://www.jeremykun.com/2023/08/10/mlir-running-and-testing-a-lowering/)

No C++ in this assignment. We use a pass that already ships with MLIR and learn
how to run it, check the IR it produces, and execute the result.

## What "lowering" means

MLIR holds many dialects at once, from abstract to concrete. `math.ctlz`
("count leading zeros") is abstract: it says *what* to compute, not how. Real
hardware may have no such instruction.

**Lowering** rewrites a high-level operation into lower-level ones, step by
step, until everything maps onto the machine. The built-in pass
`--convert-math-to-funcs` performs one such step: it replaces `math.ctlz` with
a function that computes the answer using a loop.

## Files

| File | What it contains |
|------|------------------|
| `tests/math_to_funcs_ctlz.mlir` | The whole assignment: input MLIR, two RUN pipelines, and both sets of checks |

Nothing was added to `lib/` or `tools/` — the pass is built in.

## One file, three readers

This is the idea that makes the file readable. Every tool ignores the others'
lines:

- **lit** (the test runner) reads only the `// RUN:` lines and runs them as
  shell commands. `%s` becomes this file's path, `%t` a temporary file. The
  test passes if every RUN command succeeds.
- **mlir-opt** reads only the MLIR; every `//` line is a comment to it.
- **FileCheck** reads only the `// CHECK…` lines and matches them against
  whatever arrives on standard input.

## The input

```mlir
func.func @test_7i32_to_29() -> i32 {
  %arg = arith.constant 7 : i32
  %0 = math.ctlz %arg : i32
  func.return %0 : i32
}
```

7 is `0000…0111` in 32 bits, so it has 29 leading zeros.

## Two independent pipelines

The file runs `mlir-opt` twice on the same input, asking two different
questions. `--check-prefix` is what keeps the two sets of checks apart — with
both using plain `CHECK:`, each run would try to match the other's patterns and
both would fail.

### Pipeline 1 — what IR did the pass produce?

```mlir
// RUN: mlir-opt %s \
// RUN:   --pass-pipeline="builtin.module(convert-math-to-funcs{convert-ctlz})" \
// RUN: | FileCheck %s --check-prefix=CHECK_IR
```

Stops after one pass and inspects the output. Run it by hand:

```bash
mlir-opt tests/math_to_funcs_ctlz.mlir \
  --pass-pipeline="builtin.module(convert-math-to-funcs{convert-ctlz})"
```

Two things appear in the output:

**The function was folded.** Because the input `7` is a constant, the pass
computed the answer at compile time:

```mlir
func.func @test_7i32_to_29() -> i32 {
  %c7_i32 = arith.constant 7 : i32
  %c29_i32 = arith.constant 29 : i32
  return %c29_i32 : i32
}
```

The checks for this:

```mlir
// CHECK_IR-LABEL: func.func @test_7i32_to_29() -> i32 {
// CHECK_IR-NOT:     call
// CHECK_IR:         %[[RES:.*]] = arith.constant 29 : i32
// CHECK_IR-NEXT:    return %[[RES]] : i32
```

`-NOT` asserts no call appears; `-NEXT` forces the return onto the line
immediately after the constant, so nothing can hide between them. Together they
prove the fold happened and no call was emitted.

**The helper is still generated.** `@__mlir_math_ctlz_i32` is emitted even
though nothing calls it — a shift-and-count loop:

```
if (x == 0) return 32;
count = 0;
for (i = 1; i < 32; i++)
    if (x < 0) break;       // top bit set
    else { count++; x <<= 1; }
return count;
```

The remaining `CHECK_IR` lines walk that function: `scf.if` for the zero case,
`scf.for` for the loop, `arith.cmpi slt` for the sign test, `arith.shli` for
the shift.

### Pipeline 2 — what number does it actually compute?

```mlir
// RUN: mlir-opt %s \
// RUN:   --pass-pipeline="builtin.module( \
// RUN:      convert-math-to-funcs{convert-ctlz}, \
// RUN:      func.func(convert-scf-to-cf,convert-arith-to-llvm), \
// RUN:      convert-func-to-llvm, \
// RUN:      convert-cf-to-llvm, \
// RUN:      reconcile-unrealized-casts)" \
// RUN: | mlir-runner -e test_7i32_to_29 -entry-point-result=i32 > %t
// RUN: FileCheck %s --check-prefix=CHECK_TEST_7i32_TO_29 < %t
```

with the expected value written as:

```mlir
// CHECK_TEST_7i32_TO_29: 29
```

Checking the shape of the IR is not the same as checking it computes the right
number. This lowers all the way to the LLVM dialect, then executes it.

Each pass strips away one more abstraction:

| Pass | What it removes |
|------|-----------------|
| `convert-math-to-funcs{convert-ctlz}` | `math.ctlz` → a function |
| `convert-scf-to-cf` | structured `scf.for` / `scf.if` → plain branches |
| `convert-arith-to-llvm` | `arith.addi` etc. → LLVM equivalents |
| `convert-func-to-llvm` | `func.func`, `call`, `return` → LLVM |
| `convert-cf-to-llvm` | branches → LLVM |
| `reconcile-unrealized-casts` | leftover type-conversion markers |

`builtin.module(...)` says which operation each pass runs on.
`func.func(convert-scf-to-cf, convert-arith-to-llvm)` means those two run once
per function; the rest run once on the whole module.

## JIT running it yourself

```bash
LLVM_BIN=~/riscv/riscv-llvm/build/bin

$LLVM_BIN/mlir-opt tests/math_to_funcs_ctlz.mlir \
  --pass-pipeline="builtin.module(convert-math-to-funcs{convert-ctlz},func.func(convert-scf-to-cf,convert-arith-to-llvm),convert-func-to-llvm,convert-cf-to-llvm,reconcile-unrealized-casts)" \
| $LLVM_BIN/mlir-runner -e test_7i32_to_29 -entry-point-result=i32
```

Prints `29`.

`mlir-runner` is a JIT compiler: it takes MLIR reduced to the LLVM dialect,
compiles it in memory, calls the function named by `-e`, and prints the result.
`-entry-point-result` gives the return type; only `i32`, `i64`, `f32` and
`void` are supported.

> The tutorial calls this tool `mlir-cpu-runner`. Recent LLVM renamed it to
> `mlir-runner`.

To watch the IR change at every step, add `--mlir-print-ir-after-all` to the
`mlir-opt` command.

## Reading the FileCheck syntax

| Written | Meaning |
|---------|---------|
| `CHECK_IR:` | find this somewhere at or after the previous match |
| `CHECK_IR-LABEL:` | a block boundary; later checks are confined to this block |
| `CHECK_IR-NEXT:` | must be on the very next line |
| `CHECK_IR-NOT:` | must **not** appear in the range before the next match |
| `CHECK_IR-SAME:` | must be on the same line as the previous match |
| `CHECK_IR-DAG:` | these may appear in any order relative to each other |
| `%[[RES:.*]]` | match `.*` here and remember it under the name `RES` |
| `%[[RES]]` | must be exactly the text `RES` captured earlier |
| `%{{.*}}` | match the regex, do not remember it |

The captures matter because SSA names in MLIR output are not stable. Writing
`%c29_i32` directly would break if the pass renumbered its values. Capturing
instead asserts the thing that really matters: that the value defined by
`arith.constant 29` is the same value that gets returned.

To see exactly which input line each check matched:

```bash
$LLVM_BIN/mlir-opt tests/math_to_funcs_ctlz.mlir \
  --pass-pipeline="builtin.module(convert-math-to-funcs{convert-ctlz})" \
| $LLVM_BIN/FileCheck tests/math_to_funcs_ctlz.mlir \
  --check-prefix=CHECK_IR -vv --dump-input=always
```

## Running the tests

```bash
cmake --build build --target check-mlir            # all tests

LIT=~/riscv/riscv-llvm/build/bin/llvm-lit
$LIT -v build/tests                                # all tests, verbose
$LIT -v build/tests/math_to_funcs_ctlz.mlir        # this test only
```

## Dependencies

```
tests/math_to_funcs_ctlz.mlir  ──needs──>  mlir-opt      (from LLVM)
                                           mlir-runner   (from LLVM)
                                           FileCheck     (from LLVM)
```

Every tool here comes from LLVM; this assignment builds nothing of its own.
Two files make them available:

- `tests/CMakeLists.txt` — `MLIR_TUTORIAL_TEST_DEPENDS` lists them so
  `check-mlir` requires them before running.
- `tests/lit.cfg.py` — the `tools` list lets a RUN line write `mlir-opt`
  instead of a full path.

`mlir-runner` also needs LLVM built with `MLIR_ENABLE_EXECUTION_ENGINE=ON`:

```bash
grep MLIR_ENABLE_EXECUTION_ENGINE ~/riscv/riscv-llvm/build/CMakeCache.txt
```

> This assignment's RUN lines call upstream `mlir-opt` because the passes are
> all built in. Our own `tutorial-opt` also registers every built-in pass, so
> swapping the name in the RUN lines would work identically. Later assignments
> use `tutorial-opt` because they add passes `mlir-opt` does not know.
