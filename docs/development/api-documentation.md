# API documentation

Spinach documents its public C++ API with **Doxygen comments in headers** and publishes
reference pages through **Zensical**, using the same docs-as-code workflow many Python
projects use with mkdocstrings.

## Source of truth

Document public symbols in `include/spinach/*.hpp`:

```cpp
/// @brief Build the angle bracket \f$\langle ij\rangle\f$ from string labels.
///
/// Returns a symbolic GiNaC expression. Does not apply simplification rules;
/// call simplify_spinor for canonical ordering or diagonal zeros.
///
/// @param i Left external label.
/// @param j Right external label.
/// @return Symbolic angle bracket.
GiNaC::ex spa(const std::string &i, const std::string &j);
```

Conventions:

- Use `///` line comments above declarations.
- Start with `@brief` for a one-line summary.
- Document `@param`, `@return`, and non-obvious behavior.
- Prefer plain names over `@ref` when cross-file links would be fragile.
- Keep narrative examples in [Spinor API](../reference/spinor-api.md); headers should
  describe the contract.

## Generated output

| Step | Tool | Output |
| --- | --- | --- |
| Extract comments | Doxygen | `build/doxygen/xml/` |
| Convert to Markdown | doxybook2 | `docs/reference/api/` |
| Build site | Zensical | `site/` |

Generated API pages are **not committed**. They are recreated during doc builds and CI.

## Commands

From the repository root:

```sh
# Regenerate API reference markdown
make docs-api

# Check public headers and generate missing API pages or check existing pages for drift
make docs-check-api

# Full docs gate: API checks + Zensical site build
make docs-check

# Local preview
make docs-serve
```

Equivalent Python entry points (after `pip install -e .` or with `PYTHONPATH=.`):

```sh
spinach-docs generate-api
spinach-docs check-doxygen
spinach-docs check-api
spinach-docs check-site
spinach-docs check
```

Scripts in `scripts/` are thin wrappers around `python -m spinach_docs`.

## Tooling layout

```text
Doxyfile                     Doxygen configuration for public headers
.doxybook/config.json        doxybook2 link prefix for Zensical URLs
spinach_docs/                Python CLI (generate/check, like mkdocstrings helpers)
scripts/generate_api_docs.sh
scripts/check_api_docs.sh
scripts/check_docs.sh
```

`make docs-api` downloads `doxybook2` into `.tools/` on first use if it is not already
on your `PATH`. Set `DOXYBOOK2=/path/to/doxybook2` to override.

## CI

GitHub Actions checks public headers, generates the API reference, and builds the Zensical site with `make docs-check` on pull requests and pushes to main.

## Adding a new public symbol

1. Declare it in the appropriate header under `include/spinach/`.
2. Add Doxygen comments at the declaration site.
3. Run `make docs-api` locally and preview with `make docs-serve`.
4. Run `make docs-check-api` before opening a PR.

If `docs-check-api` reports stale output, regenerate with `make docs-api`.
