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

## One-time setup

Point these at *your* LLVM build. Nothing else in this repository or its
documentation mentions a specific path, so this is the only line anyone has to
change.

```bash
export LLVM_BUILD_DIR=/path/to/your/llvm-project/build
export PATH="$LLVM_BUILD_DIR/bin:$PATH"
```

Check that it worked:

```bash
which mlir-opt llvm-lit     # should print paths under your LLVM build
ls $LLVM_BUILD_DIR/lib/cmake/mlir
```

To avoid retyping it, put those two lines in your `~/.bashrc`, or in a file you
`source` before working on this repo.

### How commands are written from here on

| Kind of program | Written as | Example |
|-----------------|-----------|---------|
| Built by this project | path relative to the repository root | `./build/tools/tutorial-opt` |
| Comes from LLVM | bare name, found via `PATH` | `llvm-lit`, `mlir-opt`, `FileCheck` |

This is the same way tools are written inside a test's `// RUN:` lines, so
there is one convention to learn rather than two. `$LLVM_BUILD_DIR` itself
appears only where a *directory* is meant, never a program.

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
llvm-lit -v build/tests

# one test
llvm-lit -v build/tests/math_to_funcs_ctlz.mlir
```

## Assignments

| # | Topic | Write-up | Status |
|---|-------|----------|--------|
| 0 | Build skeleton and test setup | [docs/assignment0.md](docs/assignment0.md) | done |
| 1 | Running and testing a lowering | [docs/assignment1.md](docs/assignment1.md) | done |
| 2 | Writing our first pass | [docs/assignment2.md](docs/assignment2.md) | done |
| 3 | TableGen for passes | [docs/assignment3.md](docs/assignment3.md) | done |
| 4 | Defining a new dialect | [docs/assignment4.md](docs/assignment4.md) | step 1 of 3 |
| 5 | Traits, folders, verifiers, canonicalization | | |
| 6 | Lowering through our own dialect | | |

Assignment 2 is plain C++. TableGen, MLIR's code generator, arrives in
assignment 3 as a refactor of code you already understand, and becomes
unavoidable in assignment 4 where dialects require it.
