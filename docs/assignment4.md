# Assignment 4 — Defining a new dialect

Tutorial:
[Defining a New Dialect](https://www.jeremykun.com/2023/08/21/mlir-defining-a-new-dialect/)

So far we have written passes that transform *other people's* dialects. Now we
create our own: **`poly10x`**, for polynomial arithmetic.

The tutorial calls it `poly`; ours is `poly10x` so it cannot collide with
anything upstream.

## What a dialect is

A dialect is a **namespace for a group of related types and operations**. You
have been using them all along:

| Dialect | Owns |
|---------|------|
| `func` | `func.func`, `func.call`, `return` |
| `arith` | `arith.addi`, `arith.muli`, `arith.constant` |
| `affine` | `affine.for`, `affine.load` |
| **`poly10x`** | **ours — empty so far** |

The prefix before the dot *is* the dialect name. When MLIR parses
`arith.addi`, it looks up the dialect named `arith` and asks it about an
operation called `addi`.

## The plan

| Step | What gets added | Status |
|------|-----------------|--------|
| 4.1 | The dialect itself — a name and nothing else | **done** |
| 4.2 | The `poly` type, so `!poly10x.poly<10>` parses | not started |
| 4.3 | Operations, so `poly10x.add` works | not started |

Each step ends with a test you can run.

---

# Step 4.1 — An empty dialect

**Goal:** get MLIR to acknowledge that a dialect called `poly10x` exists. No
types, no operations yet.

## Files

| File | What it contains |
|------|------------------|
| `lib/Dialect/Poly10x/Poly10xDialect.td` | The description TableGen reads |
| `lib/Dialect/Poly10x/Poly10xDialect.h` | Pulls in the generated declaration |
| `lib/Dialect/Poly10x/Poly10xDialect.cpp` | Pulls in the generated definitions, plus `initialize()` |
| `lib/Dialect/Poly10x/CMakeLists.txt` | Runs the generator, builds the library |
| `lib/Dialect/CMakeLists.txt` | Adds the `Poly10x` subdirectory |
| `lib/CMakeLists.txt` | Adds the `Dialect` subdirectory |
| `tools/tutorial-opt.cpp` | Registers the dialect |
| `tools/CMakeLists.txt` | Links the new library |
| `tests/poly10x_dialect.mlir` | The test |

## The description

`lib/Dialect/Poly10x/Poly10xDialect.td`

```tablegen
include "mlir/IR/DialectBase.td"

def Poly10x_Dialect : Dialect {
    let name = "poly10x";
    let summary = "A dialect for polynomial arithmetic";
    let description = [{
        Polynomials with i32 coefficients, of a fixed maximum degree.
    }];
    let cppNamespace = "::mlir::tutorial::poly10x";
}
```

Only two fields do real work:

- **`name`** — the prefix in the IR text. This is what makes `poly10x.add`
  and `!poly10x.poly<10>` route to our dialect.
- **`cppNamespace`** — which C++ namespace the generated class goes in. Note
  it is a *string*: TableGen does not understand C++, it just pastes this text
  into the output.

## Two generated files, not three sections

Assignment 3 had one `.inc` file with three `#ifdef` chapters. Dialects work
differently — the generator writes **two separate files**:

```cmake
set(LLVM_TARGET_DEFINITIONS Poly10xDialect.td)
mlir_tablegen(Poly10xDialect.h.inc -gen-dialect-decls -dialect=poly10x)
mlir_tablegen(Poly10xDialect.cpp.inc -gen-dialect-defs -dialect=poly10x)
add_public_tablegen_target(TutorialPoly10xDialectIncGen)

add_library(MLIRPoly10x Poly10xDialect.cpp)
add_dependencies(MLIRPoly10x TutorialPoly10xDialectIncGen)
target_link_libraries(MLIRPoly10x PUBLIC MLIRIR)
```

| Generator flag | Output | Included by | Contains |
|----------------|--------|-------------|----------|
| `-gen-dialect-decls` | `.h.inc` | our `.h` | the class declaration |
| `-gen-dialect-defs` | `.cpp.inc` | our `.cpp` | the method bodies |

**`-dialect=poly10x`** says which dialect in the `.td` to emit. A single `.td`
could define several.

No `#define` is needed here, because there is nothing to choose between — each
file has exactly one thing in it.

`MLIRIR` is the library holding MLIR's core classes: `Dialect`, `MLIRContext`,
`Type`, `Operation`.

---

## The generated C++, explained

This is the part worth slowing down on. Here is the **entire** generated
declaration:

```cpp
namespace mlir::tutorial::poly10x {

class Poly10xDialect : public ::mlir::Dialect {
  explicit Poly10xDialect(::mlir::MLIRContext *context);

  void initialize();
  friend class ::mlir::MLIRContext;
public:
  ~Poly10xDialect() override;
  static constexpr ::llvm::StringLiteral getDialectNamespace() {
    return ::llvm::StringLiteral("poly10x");
  }
};

}
MLIR_DECLARE_EXPLICIT_TYPE_ID(::mlir::tutorial::poly10x::Poly10xDialect)
```

Taking the C++ one piece at a time:

### `namespace mlir::tutorial::poly10x { ... }`

A **namespace** is a name prefix that stops different libraries from clashing.
Our class's full name is `mlir::tutorial::poly10x::Poly10xDialect`, so it can
never collide with someone else's `Poly10xDialect`. This came straight from the
`cppNamespace` string in the `.td`.

### `class Poly10xDialect : public ::mlir::Dialect`

**Inheritance.** `Poly10xDialect` *is a* `::mlir::Dialect` and gets all of that
class's behaviour for free. MLIR can hold a `Dialect*` pointing at our object
without knowing anything about polynomials.

The **leading `::`** in `::mlir::Dialect` means "start from the very top-level
namespace." Without it, the compiler would first look for
`mlir::tutorial::poly10x::mlir::Dialect` — which does not exist, but in a
larger project a name like that *could*, and would silently pick the wrong
class. Generated code uses `::` everywhere precisely because it cannot know
what namespace it will be pasted into.

### `explicit Poly10xDialect(::mlir::MLIRContext *context);` — and it is private

A **constructor** — the function that runs when an object is created. Notice it
sits *above* the `public:` label, which means it is **private**: you cannot
write `Poly10xDialect d;` yourself.

That is deliberate. Dialects are owned by the `MLIRContext`, which guarantees
exactly one instance of each dialect exists. Making the constructor private
makes that rule impossible to break by accident.

**`explicit`** blocks accidental implicit conversion — it stops a stray
`MLIRContext*` from silently turning into a dialect in some function call.

### `friend class ::mlir::MLIRContext;`

If the constructor is private, *somebody* has to be able to call it.
**`friend`** grants one specific other class access to your private members.
Here it says: "only `MLIRContext` may construct me."

So the ownership rule is enforced by the language:

```
MLIRContext  ──may construct──>  Poly10xDialect
anyone else  ──cannot──────────>  (compile error)
```

### `void initialize();`

Also private, also called only by the context — from inside the constructor, as
you can see in the generated `.cpp.inc`:

```cpp
Poly10xDialect::Poly10xDialect(::mlir::MLIRContext *context)
    : ::mlir::Dialect(getDialectNamespace(), context,
                      ::mlir::TypeID::get<Poly10xDialect>())
{
  initialize();
}
```

**TableGen declares `initialize()` but never defines it.** That is the one
piece we must write. It is the hook where a dialect announces what it owns:

```cpp
void Poly10xDialect::initialize() {}
```

Empty for now. In step 4.2 it will call `addTypes<...>()`, and in 4.3
`addOperations<...>()`. If you forget to define it, the build fails at *link*
time, not compile time:

```
undefined reference to `Poly10xDialect::initialize()'
```

That error means "you promised this function exists and never wrote it."

The `: ::mlir::Dialect(...)` part before the `{` is an **initializer list** — it
runs the parent class's constructor first, handing it the dialect's name and
the context.

### `~Poly10xDialect() override;`

A **destructor** — runs when the object is destroyed. **`override`** tells the
compiler "this replaces a virtual function from the parent." If the signature
did not actually match one, you would get an error instead of silently
creating an unrelated function. The destructor is virtual in `Dialect` so that
deleting through a `Dialect*` destroys the real object properly.

### `static constexpr ::llvm::StringLiteral getDialectNamespace()`

- **`static`** — belongs to the class, not to any instance. You call it as
  `Poly10xDialect::getDialectNamespace()` with no object at all. That matters
  because MLIR needs the name *before* the dialect is constructed.
- **`constexpr`** — computable at compile time, so the string costs nothing at
  runtime.
- **`::llvm::StringLiteral`** — LLVM's type for a compile-time constant string.
  Cheaper than `std::string`, which would allocate memory.

### `MLIR_DECLARE_EXPLICIT_TYPE_ID(...)` / `MLIR_DEFINE_EXPLICIT_TYPE_ID(...)`

A **macro** — text the preprocessor expands before compiling. This pair gives
the class a unique runtime identifier, so MLIR can ask "which dialect is this?"
without C++ RTTI (which LLVM often disables for speed and size).

Note the split: `DECLARE` goes in the header, `DEFINE` in the `.cpp`. That is
the ordinary C++ rule — declarations may be repeated in many translation units,
definitions must appear exactly once, or the linker reports a duplicate symbol.

### Summary of what we wrote versus what was generated

| | Wrote by hand | Generated |
|---|---|---|
| `.td` description | 8 lines | — |
| `initialize()` | 1 line | — |
| class declaration | — | 15 lines |
| constructor, destructor, name accessor, TypeID | — | ~15 lines |

---

## Our two files

`Poly10xDialect.h`:

```cpp
#include "mlir/IR/DialectImplementation.h"
#include "lib/Dialect/Poly10x/Poly10xDialect.h.inc"
```

`Poly10xDialect.cpp`:

```cpp
#include "lib/Dialect/Poly10x/Poly10xDialect.h"
#include "lib/Dialect/Poly10x/Poly10xDialect.cpp.inc"

namespace mlir {
namespace tutorial {
namespace poly10x {

void Poly10xDialect::initialize() {}

} } }
```

The `.cpp.inc` is included **outside** the namespace blocks, because the
generated file opens `namespace mlir::tutorial::poly10x` itself. Our
`initialize()` definition then has to open the same namespaces to match.

## Registering it

In `tools/tutorial-opt.cpp`:

```cpp
#include "lib/Dialect/Poly10x/Poly10xDialect.h"
...
registry.insert<mlir::tutorial::poly10x::Poly10xDialect>();
```

`registry` is the same `DialectRegistry` from assignment 0. `insert<T>()` adds
our dialect to the list this tool can parse and print. Note it is passed as a
*template argument*, not an object — remember the constructor is private, so
the registry stores a recipe for building it and lets the `MLIRContext` do the
actual construction later.

## Running it

```bash
cmake --build build
./build/tools/tutorial-opt --show-dialects
```

`poly10x` now appears in the list:

```
Available Dialects: acc,affine,amdgpu,...,pdl,pdl_interp,poly10x,ptr,quant,...
```

## The test

An empty dialect has no types and no operations, so there is no IR we can write
that uses it. What we *can* check is that it is registered:

```mlir
// RUN: tutorial-opt --show-dialects | FileCheck %s

// CHECK:      Available Dialects:
// CHECK-SAME: poly10x
```

`--show-dialects` prints the list and exits without reading a file, which is
why `%s` is not passed to `tutorial-opt` here — only to `FileCheck`, which
still needs it to find the CHECK lines.

```bash
llvm-lit -v build/tests/poly10x_dialect.mlir
```

## What we cannot do yet

Try using the dialect in real IR:

```bash
$ cat > /tmp/p.mlir <<'EOF'
func.func @f(%a: !poly10x.poly<10>) -> !poly10x.poly<10> {
  func.return %a : !poly10x.poly<10>
}
EOF
$ ./build/tools/tutorial-opt /tmp/p.mlir
error: dialect 'poly10x' provides no type parsing hook
```

MLIR found our dialect — the name resolved — but the dialect has no idea what
`poly<10>` means. That is exactly what step 4.2 adds.

The **`!`** in `!poly10x.poly<10>` is the sigil MLIR uses for a dialect-defined
type. Builtin types like `i32` and `memref<4xi32>` need no sigil; anything from
a dialect does.

## Check yourself before step 4.2

- Why is the constructor private, and how does `MLIRContext` still call it?
- What does `friend` do, and what would break without it here?
- Why is `getDialectNamespace()` `static`?
- We never defined the constructor or destructor. Where did they come from?
- What error do you get if you delete `void Poly10xDialect::initialize() {}`,
  and at which stage of the build?

---

# Step 4.2 — The poly type

Not started.

# Step 4.3 — Operations

Not started.
