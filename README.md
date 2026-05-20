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

The `examples/amplitude_basis.cpp` program shows an Antares-style rational spinor term and the current Schouten simplification boundary.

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
- string and `GiNaC::symbol` label overloads
- recursive simplification through sums, products, and powers
- antisymmetry for angle and square brackets
- symmetry for Mandelstam invariants
- regression tests for rational spinor terms, idempotent simplification, and current Schouten limitations

Limitations:

- spinor chains are represented only as symbolic placeholders
- no Schouten identities
- no momentum-conservation system
- no massive-spinor support
- no dimensional-regularization model
- no full expression canonicalization

## Roadmap

- introduce a richer internal representation for spinor chains
- add Schouten and momentum-conservation simplifiers
- support assumptions and particle ordering contexts
- add massive spinor-helicity objects
- improve pretty-printing for bracket notation
- expand examples into realistic amplitude manipulations
