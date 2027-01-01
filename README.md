# Spinach

Spinach is a GiNaC-based symbolic algebra library for spinor-helicity calculations in C++.

Spinach manipulates brackets, Mandelstam invariants, ordered spinor chains, and massive polarization vectors as GiNaC expressions. You can supply mass-shell and momentum-conservation assumptions for a particular scattering process.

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
    auto reduced = to_mandelstam(expr);  // sij("1", "2")

    std::cout << reduced << std::endl;
}
```

The amplitude example simplifies an Antares-style rational term and reduces a Schouten combination to zero. The amplitude regression test evaluates the angle and square forms of a four-gluon tree amplitude at two exact rational scattering points. [C++ example](examples/amplitude_basis.cpp) · [Phase-space fixtures](tests/test_amplitudes.cpp)

## Exact amplitude search

The opt-in `simplify_amplitude` API returns a GiNaC expression, its domain and a derivation. The existing `simplify_spinor` API is unchanged. With exploration enabled, the published five-gluon plateau goes from 11 to 12 terms on the first step and reaches one term after 14 steps. Greedy reduction stops at 11.

```sh
build/examples/amplitude_search
build/spinach search examples/search.yaml --explore --seed 0 > build/proof.json
build/spinach verify examples/search.yaml build/proof.json
```

[Search, replay and phase space](docs/reference/search-cli.md) · [C++ example](examples/amplitude_search.cpp) · [Reproduce the measured comparisons](benchmarks/search/README.md) · [Worked report (PDF)](benchmarks/search/report.pdf)

## Closed fermion traces in symbolic D

After applying Feynman rules to a diagram, write each closed-line numerator as a sum of ordered gamma words with commuting coefficients. Spinach reduces these words on the CPU and returns an expanded GiNaC expression. For example, contracting the repeated index in the following trace gives `4*(2-D)*dot("p","q")`.

```cpp
#include <spinach/dirac.hpp>
#include <spinach/tensor.hpp>

int main() {
    using namespace spinach;
    GiNaC::symbol D("D");
    GammaFactor mu{DiracKind::Index, "mu"};
    GammaFactor p{DiracKind::Slash, "p"}, q{DiracKind::Slash, "q"};
    const auto result = reduce_dirac_trace({mu, p, mu, q}, D);
    return (result - 4 * (2 - D) * dot("p", "q")).expand().is_zero() ? 0 : 1;
}
```

Use `reduce_dirac_sum` for a weighted numerator. It collects identical ordered words before tracing and combines equal products with exact coefficients. The default prescription supports paired anticommuting γ₅ insertions. For the ’t Hooft–Veltman prescription, supply an oriented physical four-frame. The C++ and YAML interfaces use the same trace conventions. [C++ and YAML examples](docs/reference/dirac.md) · [Reducer implementation](docs/reference/internal-design.md#closed-dirac-traces)

On an Apple M3, the single 12-slash trace took 6.26 ms of median process CPU in Spinach and 5.89 ms in serial FORM 5.0.2. On the synthetic 8,192-term symbolic-D batch, the medians were 14.76 ms and 27.19 ms, respectively. Both measurements include startup and parsing. [FORM comparisons, peak memory and reproduction instructions](benchmarks/README.md)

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

Supported operators are `spa`, `spb`, `sij`, `mspa`, `mspb`, `mass`, `lg_eps`, `epsv`, `dot`, `metric`, `chain`, `chain_endpoints`, `chain_slash`, `chain_gamma`, `expand_massless_chain`, `trace_massless_slashes`, `dirac_trace`, `to_mandelstam`, `add`, `mul`, `pow`, `neg`, `symbol`, and `number`. Supported output formats are `internal` and `latex`. The examples show how to supply kinematic assumptions in YAML. [Examples](docs/examples.md)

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
- `to_mandelstam` conversion for matched bracket pairs and their integer powers in numerators and denominators
- Mandelstam elimination for explicitly conserved all-outgoing sets of massless momenta
- same-momentum massive spinor contractions to symbolic masses and little-group epsilon tensors
- exact massive-vector transversality for `dot(p, epsv(p, I, J, mu))`
- unique metric contractions into explicit `epsv` Lorentz indices
- a Euclidean transverse metric and exact rank-two angular average in `2 - 2 epsilon` transverse dimensions
- context-dependent mass-shell reductions for `dot(p, p)`
- oriented chains with ordered slash and gamma insertions
- alternating-bracket expansions for individual massless slash chains and four-dimensional Dirac traces of massless slashes
- single closed fermion traces and weighted sums in symbolic dimension, with free and summed Lorentz indices
- LaTeX-like display formatting via `format_latex`
- regression tests for rational spinor terms, idempotent simplification, and Schouten reduction

## Roadmap

Open algebra work includes open fermion chains and contractions between multiple traces, massive vector normalization and polarization sums, and further dimension-dependent tensor identities. The massless evaluator supports exact complex rationals and high-precision spinors. The interchange codec supports rational bracket expressions. [Full roadmap](docs/development/roadmap.md)
