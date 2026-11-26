# Build and Test

## Build targets

```sh
make configure
make build
make test
make example
```

`make configure` creates `build/` with Meson if it does not already exist. `make build` runs Ninja. `make test` runs Meson tests. `make example` runs both example executables.

## Formatting

```sh
make format
```

This runs `clang-format` over public headers, implementation files, tests, and examples.

## Documentation

```sh
make docs-api
make docs
make docs-serve
make docs-check-api
make docs-check
make docs-clean
```

The docs environment is created in `.venv-docs` from `pyproject.toml`. Zensical writes the static site to `site/`.

C++ API reference pages under `docs/reference/api/` are generated from Doxygen comments in `include/spinach/*.hpp`. `make docs` runs this step automatically via `scripts/generate_api_docs.sh` / `spinach-docs generate-api`.

`make docs-check-api` verifies that public headers are documented and that generated API markdown is up to date. `make docs-check` also builds the Zensical site.

Tooling lives in `spinach_docs/` (Python CLI) and `scripts/`. See [API Documentation](api-documentation.md) for comment conventions and CI details.

If you switch between host and Docker builds, the Makefile recreates `.venv-docs` when the existing `zensical` executable is not runnable in the current environment.

## Docker

```sh
make docker-build
make docker-shell
```

The development image installs the C++ toolchain, Meson/Ninja, GiNaC, CLN, formatting/debugging tools, Python virtualenv support, and Zensical documentation dependencies.

The image also installs CLI11 and yaml-cpp so the optional YAML-driven `spinach` executable is built by default.

## Test philosophy

The tests are intentionally assert-based and small. They cover:

- public umbrella header inclusion
- object construction
- bracket antisymmetry
- Mandelstam symmetry
- recursive simplification in sums and products
- powers and reciprocal factors
- Schouten identity reduction for angle and square bracket bilinears
- explicit mass-shell and massless momentum-conservation assumptions
- chirality and orientation of massless slash chains and traces
- unique metric contraction and free-index conflicts
- idempotence

The `amplitudes` test in `tests/test_amplitudes.cpp` evaluates two rational massless four-point scattering events. It computes brackets from spinor determinants and invariants independently as twice the Lorentz dot product. The angle and square forms of the stripped four-gluon tree amplitude both give `1/90` at the first point and `1/20` at the second. It also checks a mixed ratio before and after bracket-to-Mandelstam conversion.

```sh
meson test -C build amplitudes --print-errorlogs
```
