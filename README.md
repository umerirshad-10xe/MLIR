# MLIR Tutorial — built from scratch with CMake

A step-by-step walk through MLIR, following
[Jeremy Kun's MLIR series](https://www.jeremykun.com/mlir/).

The tutorial uses **Bazel**. This repository uses **CMake** instead, against an
LLVM that is already built on your machine. The C++ is the same idea; only the
build files differ.

Each assignment is written up separately in [`docs/`](docs/).

---

## Prerequisites

A built copy of LLVM with MLIR enabled.

**Set this once per shell.** Every command in this repository's documentation
refers to your LLVM build through it, so nobody has to guess where yours lives:

```bash
export LLVM_BUILD_DIR=/path/to/your/llvm-project/build
```

Check that it points somewhere real:

```bash
ls $LLVM_BUILD_DIR/bin/mlir-opt
ls $LLVM_BUILD_DIR/lib/cmake/mlir
```

### How paths are written in these docs

| Kind of program | Written as | Example |
|-----------------|-----------|---------|
| Built by this project | path relative to the repository root | `./build/tools/tutorial-opt` |
| Comes from LLVM | `$LLVM_BUILD_DIR/bin/...` | `$LLVM_BUILD_DIR/bin/llvm-lit` |

Inside a test's `// RUN:` lines, tools are written as bare names
(`tutorial-opt`, `mlir-opt`, `FileCheck`). The test runner resolves those
itself — see `tests/lit.cfg.py` — so tests never contain a machine-specific
path.

## Building

```bash
./_build.sh $LLVM_BUILD_DIR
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
$LLVM_BUILD_DIR/bin/llvm-lit -v build/tests

# one test
$LLVM_BUILD_DIR/bin/llvm-lit -v build/tests/ctlz_runtime.mlir
```

## Assignments

| # | Topic | Write-up | Status |
|---|-------|----------|--------|
| 0 | Build skeleton and test setup | [docs/assignment0.md](docs/assignment0.md) | done |
| 1 | Running and testing a lowering | [docs/assignment1.md](docs/assignment1.md) | done |
| 2 | Writing our first pass | [docs/assignment2.md](docs/assignment2.md) | step 2 of 4 |
| 3 | TableGen for passes | | |
| 4 | Defining a new dialect | | |
| 5 | Traits, folders, verifiers, canonicalization | | |
| 6 | Lowering through our own dialect | | |

Assignment 2 is plain C++, written in four small steps. TableGen, MLIR's code
generator, arrives in assignment 3 as a refactor of code you already
understand, and becomes unavoidable in assignment 4 where dialects require it.
