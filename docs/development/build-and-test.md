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

## Landing a pull request

Open the PR against `main`. From the GitButler workspace that owns its branch,
use the PR number in these commands. For a draft, mark it ready first.

```sh
but pr set-ready <PR-number>
but pr auto-merge <PR-number>
```

Enable auto-merge while checks are pending. GitHub waits for both
`cli-enabled` (the CLI-enabled Meson suite) and `site` (the documentation
build) to pass. To cancel before the merge, use
`but pr auto-merge --off <PR-number>`. A maintainer with write access must
approve CI runs from external fork contributors. That approval permits CI
to run; enabling auto-merge is a separate decision.

## Dirac reduction benchmark

Development snapshot `28de7e3` on `leo/dirac-traces` adds utilities for
closed fermion traces in a caller-supplied dimension. This snapshot is
separate from the existing 4D massless slash-trace API. Use
`reduce_dirac_trace` for an ordered word of gamma matrices and off-shell
slashes, `reduce_dirac_trace_hv` for the oriented four-frame prescription
for gamma five, and `reduce_dirac_sum` to collect weighted copies of the same
word before tracing. For example, contracting the repeated index in
`tr(γμ slash(p) γ^μ slash(q))` gives `4(2−D) p·q` with `tr(1) = 4`.

The branch's benchmark checked 15 exact symbolic differences against serial
FORM 5.0.2. All vanished. Selected first-run results on an Apple M3 were:

| Workload | Spinach | FORM |
| --- | ---: | ---: |
| One trace with 12 distinct slashes, symbolic D | 18.06 ms | 12.53 ms |
| 8,192 synthetic weighted words, symbolic D | 38.07 ms | 41.30 ms |
| Same batch, D = 2−2ε | 33.65 ms | 47.83 ms |

Each entry is median wall time over five interleaved processes after warmup,
including startup, parsing, reduction, and collection. The last row substitutes
the dimension of the entire trace. The snapshot contains the raw measurements
in `benchmarks/dirac-form-conversion2-m3.csv`; reproduce them from a release
build there with `python3 benchmarks/dirac_bench.py --build build-dirac --batch 8192 --samples 5`.
