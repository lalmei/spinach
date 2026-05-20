# Examples

The project ships small C++ examples under `examples/`.

Run all examples with:

```sh
make example
```

Or run a specific executable after building:

```sh
./build/examples/basic
./build/examples/amplitude_basis
```

## Basic simplification

`examples/basic.cpp` constructs a simple spinor product and applies the recursive simplifier:

```cpp
auto expr = spa("1", "2") * spb("2", "1");
auto reduced = simplify_spinor(expr);
```

The square bracket is reordered, so the expression picks up a minus sign.

Expected output currently uses Spinach's internal GiNaC symbol names:

```text
-__spinach_spa(1,2)*__spinach_spb(1,2)
```

Pretty bracket printing is planned, but not implemented.

## Rational basis term

`examples/amplitude_basis.cpp` is inspired by the way reconstructed amplitude repositories store rational spinor-helicity terms. It canonicalizes a denominator-heavy expression:

```cpp
const auto basis_term =
    GiNaC::pow(spa("6", "4"), 2) /
    (spa("2", "1") * spa("3", "2") * spa("4", "3") * spa("6", "5"));
```

Spinach currently canonicalizes bracket order, including powers and reciprocal factors.

The canonical denominator contains the ordered brackets:

```text
spa("1", "2")
spa("2", "3")
spa("3", "4")
spa("5", "6")
```

The squared numerator becomes `spa("4", "6")^2`. The sign from reversing `spa("6", "4")` drops out because the factor is squared.

## Schouten boundary

The same example includes the standard angle-bracket Schouten combination:

```cpp
spa("1", "2") * spa("3", "4") +
spa("1", "3") * spa("4", "2") +
spa("1", "4") * spa("2", "3");
```

This is intentionally not reduced to zero yet. It is a regression marker for the current scope and a clear target for the future Schouten layer.

## Writing your own example

New examples should be small and runnable. Add the source file under `examples/`, then register it in `examples/meson.build`:

```meson
my_example = executable(
  'my_example',
  'my_example.cpp',
  dependencies: spinach_dep,
  install: false,
)
```

If the example is useful as part of the standard smoke test, add it to the `example` target in the `Makefile`.
