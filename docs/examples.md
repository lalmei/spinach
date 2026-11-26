# Examples

The project ships small C++ and YAML examples under `examples/`.

Run all examples with:

```sh
make example
```

Or run a specific executable after building:

```sh
./build/examples/basic
./build/examples/amplitude_basis
```

Run the YAML CLI examples with:

```sh
make cli-example
```

Or run them one at a time after building:

```sh
./build/spinach eval examples/basic.yaml
./build/spinach eval --format latex examples/basic.yaml
./build/spinach eval examples/rational_basis.yaml
./build/spinach eval examples/schouten.yaml
```

## Basic simplification

`examples/basic.cpp` constructs a simple spinor product and applies the recursive simplifier:

```cpp
auto expr = spa("1", "2") * spb("2", "1");
auto reduced = simplify_spinor(expr);
```

The square bracket is reordered, so the expression picks up a minus sign.

Expected output with the default internal format uses Spinach's GiNaC symbol names:

```text
-__spinach_spa(1,2)*__spinach_spb(1,2)
```

Use `format_latex` or the CLI `--format latex` option for bracket notation.

The same expression can be written for the YAML CLI as:

```yaml
expression:
  mul:
    - spa: ["1", "2"]
    - spb: ["2", "1"]
simplify: true
```

Run it with:

```sh
./build/spinach eval examples/basic.yaml
./build/spinach eval --format latex examples/basic.yaml
```

The `latex` output format renders the same simplified result as:

```text
-\langle 1\,2\rangle [1\,2]
```

You can also put `format: latex` in the YAML file when the display format should travel with the example.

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

The YAML form uses `pow` with an exponent of `-1` to represent the denominator:

```yaml
expression:
  mul:
    - pow:
        base:
          spa: ["6", "4"]
        exponent:
          number: 2
    - pow:
        base:
          mul:
            - spa: ["2", "1"]
            - spa: ["3", "2"]
            - spa: ["4", "3"]
            - spa: ["6", "5"]
        exponent:
          number: -1
simplify: true
```

Run it with:

```sh
./build/spinach eval examples/rational_basis.yaml
./build/spinach eval --format latex examples/rational_basis.yaml
```

## Schouten simplification

The same example includes the standard angle-bracket Schouten combination:

```cpp
spa("1", "2") * spa("3", "4") +
spa("1", "3") * spa("4", "2") +
spa("1", "4") * spa("2", "3");
```

`simplify_spinor` reduces this expression to zero. The CLI example encodes the same case:

```yaml
expression:
  add:
    - mul:
        - spa: ["1", "2"]
        - spa: ["3", "4"]
    - mul:
        - spa: ["1", "3"]
        - spa: ["4", "2"]
    - mul:
        - spa: ["1", "4"]
        - spa: ["2", "3"]
simplify: true
```

Expected output:

```text
0
```

Run it with:

```sh
./build/spinach eval examples/schouten.yaml
./build/spinach eval --format latex examples/schouten.yaml
```

## Four-point momentum conservation

At four massless points, an all-outgoing momentum sum gives
`p1 + p2 = -(p3 + p4)`. Squaring both sides gives `s12 = s34`.
The following document converts the bracket product to `s12` and
checks this equality. Run `build/spinach eval examples/four_point.yaml`
to get `0`.

```yaml
kinematics:
  massless: ["1", "2", "3", "4"]
  momentum_conservation:
    - ["1", "2", "3", "4"]
expression:
  add:
    - to_mandelstam:
        mul:
          - spa: ["1", "2"]
          - spb: ["2", "1"]
    - neg: {sij: ["3", "4"]}
simplify: true
```

Use `simplify: true` or `--simplify` to apply the declared kinematics.
Without the conservation declaration, the difference of the two invariants
remains symbolic. The `massive` list also accepts labels for mass-shell rules.

For a chain of null momenta, the expression below expands `<a|p|b]`
to `<a p>[p b]`. Use `chirality: square` for a square bracket on the left.
The operator takes the endpoints and slash momenta as null. The CLI reports an error if any is declared massive.

```yaml
expression:
  expand_massless_chain:
    chirality: angle
    chain: {chain: [a, p, b]}
format: latex
```

Use `trace_massless_slashes: [a, b, c, d]` to evaluate the four-dimensional
Dirac trace of the four ordered null slashes. Across a YAML expression,
a bare scalar name and `{symbol: name}` refer to the same GiNaC symbol.
An explicit `--format` overrides the display format in the document.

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
