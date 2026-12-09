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

The [closed fermion trace API](../reference/dirac.md) reduces traces in a caller-supplied dimension. Use
`reduce_dirac_trace` for an ordered word of gamma matrices and off-shell
slashes, `reduce_dirac_trace_hv` for the oriented four-frame prescription
for gamma five, and `reduce_dirac_sum` to collect weighted copies of the same
word before tracing. For example, contracting the repeated index in
`tr(γμ slash(p) γ^μ slash(q))` gives `4(2−D) p·q` with `tr(1) = 4`.

Build Spinach in release mode and run the trace and polarization fixtures with serial FORM on `PATH`:

```sh
meson setup --buildtype release build-dirac
meson compile -C build-dirac
python3 benchmarks/dirac_bench.py --build build-dirac --batch 8192 --samples 5
```

Before timing each fixture, the driver translates Spinach’s result to FORM and requires the expanded difference from FORM’s result to vanish. The suite covers ordinary and axial polarization numerators, paired and HV γ₅, and the mixed batch in symbolic D and at D = 2−2ε. The batch consists of numerator terms after rule insertion.

| Workload | Spinach CPU (ms) | FORM CPU (ms) | Spinach peak RSS (MiB) | FORM peak RSS (MiB) |
| --- | ---: | ---: | ---: | ---: |
| Single 12-slash trace, symbolic D | 6.26 | 5.89 | 7.16 | 5.59 |
| 8,192 terms, symbolic D | 14.76 | 27.19 | 9.75 | 10.45 |
| 8,192 terms, D = 2−2ε | 13.64 | 32.27 | 9.28 | 12.62 |

These recorded Apple M3 results used GiNaC 1.8.10 and serial FORM 5.0.2. They are medians from a separate 36-block comparison of fresh processes with balanced engine order. CPU includes startup, parsing, reduction and teardown. Memory is the median of the individual processes’ peak resident set sizes. The repository’s `benchmarks/final-sum-resources.md` contains both full 15-fixture runs, the paired comparison and links to the raw measurements.
