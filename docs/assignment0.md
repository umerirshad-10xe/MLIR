# Assignment 0 — Build skeleton and test setup

No MLIR passes yet. This sets up a project that compiles, a driver program, and
a working test runner.

## Files

| File | What it does |
|------|--------------|
| `CMakeLists.txt` | Finds the prebuilt LLVM/MLIR, sets include paths, adds the subdirectories |
| `_build.sh` | One command: configure, compile, test |
| `tools/tutorial-opt.cpp` | The driver program |
| `tools/CMakeLists.txt` | Builds `tutorial-opt` |
| `tests/lit.cfg.py` | Tells the test runner what a test is and where the tools are |
| `tests/lit.site.cfg.py.in` | Template; CMake fills in the real paths |
| `tests/CMakeLists.txt` | Creates the `check-mlir` build target |
| `tests/roundtrip.mlir` | A smoke test |
| `lib/CMakeLists.txt` | Empty for now; our passes go here |

## The driver — `tools/tutorial-opt.cpp`

```cpp
int main(int argc, char **argv) {
    mlir::DialectRegistry registry;
    mlir::registerAllDialects(registry);
    mlir::registerAllPasses();

    return mlir::asMainReturnCode(
        mlir::MlirOptMain(argc, argv, "Tutorial Pass Driver", registry));
}
```

1. **`DialectRegistry`** — a *dialect* is a group of related operations. `func`
   provides `func.func` and `return`; `arith` provides `arith.addi`; `affine`
   provides `affine.for`. The registry is the list of dialects this program can
   read.
2. **`registerAllDialects`** — adds every dialect shipped with MLIR, so we can
   parse almost any `.mlir` file.
3. **`registerAllPasses`** — adds every pass shipped with MLIR, so flags like
   `--convert-math-to-funcs` are recognized. Without this line they are
   rejected as unknown arguments.
4. **`MlirOptMain`** — MLIR's ready-made `main`: argument parsing, file
   reading, running passes, printing. We write none of that.

This is the same `main` upstream `mlir-opt` uses, so `tutorial-opt` is a
superset of it.

## Build files

`tools/CMakeLists.txt`:

```cmake
add_llvm_executable(tutorial-opt tutorial-opt.cpp)

target_link_libraries(tutorial-opt
    PRIVATE
    MLIROptLib               # MlirOptMain()
    MLIRRegisterAllDialects  # registerAllDialects()
    MLIRRegisterAllPasses    # registerAllPasses()
)
```

`add_llvm_executable` is LLVM's version of `add_executable`; it applies the
compile settings LLVM expects. Each library named here supplies one of the
functions used in `main`.

Top-level `CMakeLists.txt`, the lines that matter:

```cmake
find_package(MLIR REQUIRED CONFIG)          # locate the prebuilt LLVM/MLIR

include_directories(${LLVM_INCLUDE_DIRS})   # for #include "llvm/..."
include_directories(${MLIR_INCLUDE_DIRS})   # for #include "mlir/..."
include_directories(${PROJECT_SOURCE_DIR})  # for #include "lib/..."

add_subdirectory(lib)                       # order matters: lib defines the
add_subdirectory(tools)                     # pass libraries, tools links them
add_subdirectory(tests)
```

The `include_directories` lines are why we write `#include "mlir/Pass/Pass.h"`
rather than a long relative path.

> The tutorial writes `#include "mlir/include/mlir/Pass/Pass.h"`. That extra
> `include/` is a Bazel detail. With CMake, drop it.

## How testing works

Tests are `.mlir` files in `tests/`. Here is all of `tests/roundtrip.mlir`:

```mlir
// RUN: tutorial-opt %s > %t
// RUN: FileCheck %s < %t

// CHECK-LABEL: func.func @add_two_numbers
func.func @add_two_numbers(%a: i32, %b: i32) -> i32 {
  // CHECK: arith.addi
  %sum = arith.addi %a, %b : i32
  return %sum : i32
}
```

One file, three readers, each ignoring the others' lines:

- **lit** (the test runner) reads only the `// RUN:` lines and runs them as
  shell commands. `%s` becomes this file's path, `%t` a temporary file. The
  test passes if every RUN command succeeds.
- **tutorial-opt** reads only the MLIR; every `//` line is a comment to it.
- **FileCheck** reads only the `// CHECK…` lines and matches them against
  whatever arrives on standard input.

So the two RUN lines mean: *run tutorial-opt on this file, save the output,
then check that output against the CHECK lines in this same file.*

`CHECK-LABEL` marks a section boundary. Plain `CHECK` means "this text appears
somewhere after the previous match".

`tests/lit.cfg.py` is what lets a RUN line say `tutorial-opt` instead of a full
path — it looks for named tools in `build/tools/` first, then in LLVM's `bin/`.

## Commands

```bash
./_build.sh ~/riscv/riscv-llvm/build     # first build

./build/tools/tutorial-opt tests/roundtrip.mlir
./build/tools/tutorial-opt --help

cmake --build build --target check-mlir  # run all tests

LIT=~/riscv/riscv-llvm/build/bin/llvm-lit
$LIT -v build/tests                      # all tests, verbose
$LIT -v build/tests/roundtrip.mlir       # one test
```

To convince yourself the test really checks something, change `arith.addi` to
`arith.muli` in the CHECK line and run it again. It should fail.

## Dependencies

```
tutorial-opt  ──links──>  MLIROptLib, MLIRRegisterAllDialects, MLIRRegisterAllPasses
                          (all prebuilt, from ~/riscv/riscv-llvm/build)

check-mlir    ──needs──>  tutorial-opt      (built here)
                          FileCheck         (from LLVM)
                          mlir-opt          (from LLVM)
```

Those requirements are listed in `MLIR_TUTORIAL_TEST_DEPENDS` in
`tests/CMakeLists.txt`. If a test calls a tool that is not in that list, the
test may run before the tool is built.
