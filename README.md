# Spinach

Spinach is a GiNaC-based symbolic algebra library for spinor-helicity calculations in C++.

The project is currently a small foundation: it provides symbolic angle brackets, square brackets, Mandelstam invariants, a first-pass recursive simplifier, tests, examples, and a development container. It is not yet a complete replacement for FORM/spinney, S@M, or SpinorHelicity4D.

## Dependencies

- C++17 compiler
- Meson
- Ninja
- pkg-config
- GiNaC
- CLN
- CLI11, optional for the command-line interface
- yaml-cpp, optional for the command-line interface
- Python 3, for documentation builds
- Docker, optional but recommended for a reproducible development shell

## Build Locally

```sh
make configure
make build
make test
make example
```

Equivalent Meson commands:

```sh
meson setup build
ninja -C build
meson test -C build
```

## Docker Development

Build the development image:

```sh
make docker-build
```

Open a shell with the repository mounted at `/workspaces/spinach`:

```sh
make docker-shell
```

The helper script does both when needed:

```sh
./scripts/dev-shell.sh
```

Inside the container:

```sh
make configure
make build
make test
make example
```

## Example

```cpp
#include <ginac/ginac.h>
#include <spinach/spinach.hpp>

#include <iostream>

int main() {
    using namespace spinach;

    auto expr = spa("1", "2") * spb("2", "1");
    auto reduced = simplify_spinor(expr);

    std::cout << reduced << std::endl;
}
```

The `examples/amplitude_basis.cpp` program shows an Antares-style rational spinor term and a standard Schouten combination reduced to zero.

## YAML CLI

When CLI11 and yaml-cpp are available, the build also produces a `spinach` executable:

```sh
build/spinach eval tests/cli_simplify.yaml
build/spinach eval --simplify path/to/expression.yaml
build/spinach eval --format latex path/to/expression.yaml
```

YAML expressions use a small operator tree:

```yaml
expression:
  mul:
    - spa: ["2", "1"]
    - spb: ["3", "1"]
simplify: true
format: latex
```

Supported operators are `spa`, `spb`, `sij`, `mspa`, `mspb`, `mass`, `lg_eps`, `epsv`, `dot`, `metric`, `chain`, `chain_endpoints`, `chain_slash`, `chain_gamma`, `add`, `mul`, `pow`, `neg`, `symbol`, and `number`. Supported output formats are `internal` and `latex`.

Runnable YAML examples live under `examples/`:

```sh
make cli-example
build/spinach eval examples/basic.yaml
build/spinach eval --format latex examples/basic.yaml
build/spinach eval examples/rational_basis.yaml
build/spinach eval examples/schouten.yaml
```

## Documentation

Documentation is built with Zensical. The Python documentation environment is declared in `pyproject.toml` and created locally under `.venv-docs`.

Public C++ API reference pages are generated from Doxygen comments in `include/spinach/*.hpp`.
See [API Documentation](docs/development/api-documentation.md) for the full workflow.

```sh
make docs-api
make docs
make docs-serve
make docs-check-api
make docs-check
```

Or use the CLI directly:

```sh
pip install -e .
spinach-docs generate-api
spinach-docs check-api
```

## Current Scope

Implemented:

- `spa(i, j)` for angle brackets `<i j>`
- `spb(i, j)` for square brackets `[i j]`
- `sij(i, j)` for Mandelstam invariants `s_{ij}`
- `mspa(p, I, q, J)` and `mspb(p, I, q, J)` for massive spinor brackets
- `mass(p)`, `lg_eps(I, J)`, and `epsv(p, I, J, mu)` for massive masses, little-group epsilon tensors, and massive vector polarization symbols
- `dot(p, q)` and `metric(mu, nu)` for Lorentz dot products and metric tensors
- `KinematicContext` for opt-in massless and massive momentum assumptions
- string and `GiNaC::symbol` label overloads
- recursive simplification through sums, products, and powers
- antisymmetry for angle and square brackets
- symmetry for Mandelstam invariants
- Schouten identity reduction for angle and square bracket bilinears
- Mandelstam elimination in sums using linear momentum-conservation relations
- same-momentum massive spinor contractions to symbolic masses and little-group epsilon tensors
- exact massive-vector transversality for `dot(p, epsv(p, I, J, mu))`
- unique metric contractions into explicit `epsv` Lorentz indices
- context-dependent mass-shell reductions for `dot(p, p)`
- structured spinor chains with slash and gamma insertions, endpoint canonicalization, and gamma sorting
- LaTeX-like display formatting via `format_latex`
- regression tests for rational spinor terms, idempotent simplification, and Schouten reduction

Limitations:

- spinor chains lack contractions, traces, and chain-to-bracket expansion
- no context-aware momentum-conservation elimination yet
- no general massive vector contractions beyond unique metric-`epsv` index replacement, normalization, or polarization sums
- no dimensional-regularization model
- no full expression canonicalization beyond bracket, Schouten, and Mandelstam rules

## Roadmap

- add chain contractions, traces, and chain-to-bracket expansion
- add context-aware momentum-conservation elimination
- support assumptions and particle ordering contexts
- add massive spinor-helicity identities and vector polarization algebra
- improve pretty-printing for bracket notation
- expand examples into realistic amplitude manipulations
