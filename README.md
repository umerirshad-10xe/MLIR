# MLIR Tutorial — built from scratch with CMake

A step-by-step walk through MLIR, following
[Jeremy Kun's MLIR series](https://www.jeremykun.com/mlir/).

The tutorial uses **Bazel**. This repository uses **CMake** instead, against an
LLVM that is already built on your machine. The C++ is the same idea; only the
build files differ.

Each assignment is written up separately in [`docs/`](docs/).

---

## Prerequisites

A built copy of LLVM with MLIR enabled. This repo was developed against one at
`~/riscv/riscv-llvm/build`. Check that these exist:

```bash
ls ~/riscv/riscv-llvm/build/bin/mlir-opt
ls ~/riscv/riscv-llvm/build/lib/cmake/mlir
```

## Building

```bash
./_build.sh ~/riscv/riscv-llvm/build
```

That configures, compiles, and runs the tests. Pass the path to *your* LLVM
build directory.

After editing a file you do not need the script again:

```bash
cmake --build build                      # compile
cmake --build build --target check-mlir  # compile, then run all tests
```

## Repository layout

```
CMakeLists.txt        top-level build file
_build.sh             one-command configure + build + test
docs/                 one write-up per assignment
lib/                  our own passes (added as we go)
tools/
  tutorial-opt.cpp    the command-line driver we build
  CMakeLists.txt
tests/
  *.mlir              the tests
  lit.cfg.py          how the test runner finds and runs tests
  lit.site.cfg.py.in  template CMake fills in with real paths
  CMakeLists.txt
```

## The `tutorial-opt` binary

`tools/tutorial-opt.cpp` is the program you run all the time. It reads an
`.mlir` file, runs whichever passes you name on the command line, and prints
the result.

It registers every dialect and every pass that ships with MLIR, so it can do
everything upstream `mlir-opt` can — plus our own passes as we write them.
**One binary for the whole tutorial.**

```bash
./build/tools/tutorial-opt --help          # every available flag
./build/tools/tutorial-opt input.mlir      # parse and print
```

## Running tests

Tests are `.mlir` files in `tests/`. Each one carries its own `// RUN:` lines
describing how to run it.

```bash
# everything
cmake --build build --target check-mlir

# everything, with per-test output
LIT=~/riscv/riscv-llvm/build/bin/llvm-lit
$LIT -v build/tests

# one test
$LIT -v build/tests/ctlz_runtime.mlir
```

## Assignments

| # | Topic | Write-up | Status |
|---|-------|----------|--------|
| 0 | Build skeleton and test setup | [docs/assignment0.md](docs/assignment0.md) | done |
| 1 | Running and testing a lowering | [docs/assignment1.md](docs/assignment1.md) | done |
| 2 | Writing our first pass | [docs/assignment2.md](docs/assignment2.md) | step 1 of 4 |
| 3 | TableGen for passes | | |
| 4 | Defining a new dialect | | |
| 5 | Traits, folders, verifiers, canonicalization | | |
| 6 | Lowering through our own dialect | | |

Assignment 2 is plain C++, written in four small steps. TableGen, MLIR's code
generator, arrives in assignment 3 as a refactor of code you already
understand, and becomes unavoidable in assignment 4 where dialects require it.
