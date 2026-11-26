# Spinach

Spinach is a GiNaC-based symbolic algebra library for spinor-helicity calculations in C++.

The current library is a foundation, not a complete replacement for FORM/spinney, S@M, SpinorHelicity4D, or Antares. It focuses on a small set of symbolic building blocks, a working Meson build, tests, examples, and a reproducible development container.

The intent is to grow toward practical symbolic manipulation of helicity amplitudes while keeping the core representation small, inspectable, and easy to test. Spinach starts with the algebraic objects that occur constantly in compact amplitude formulae: angle brackets, square brackets, Mandelstam invariants, and spinor chains.

## What works today

- Angle brackets with `spa(i, j)` for `<i j>`
- Square brackets with `spb(i, j)` for `[i j]`
- Mandelstam invariants with `sij(i, j)` for `s_{ij}`
- Massive spinor brackets, masses, little-group epsilon tensors, and massive vector polarization symbols
- Lorentz dot products and metric tensors with `dot(a, b)` and `metric(mu, nu)`
- Opt-in kinematic contexts for explicit massless and massive momentum assumptions
- Recursive simplification through sums, products, and powers
- Canonical bracket ordering
- Schouten identity reduction for angle and square bracket bilinears
- Mandelstam elimination in sums from linear momentum-conservation relations
- Structured spinor chains with slash and gamma insertions, endpoint canonicalization, and gamma sorting
- Exact transversality for `dot(p, epsv(p, I, J, mu))`
- Unique metric contractions into explicit `epsv` Lorentz indices
- Context-dependent mass-shell reductions for `dot(p, p)`
- LaTeX-like display formatting for Spinach expressions

## Project goals

Spinach should be useful as a C++ symbolic layer for amplitude work where expressions are naturally written in spinor-helicity notation. The first design constraint is that the objects remain normal GiNaC expressions, so users can combine Spinach with GiNaC expansion, collection, substitution, and printing workflows.

The short-term goal is a reliable algebraic core with regression tests. The longer-term goal is a layered system for assumption-aware momentum contexts, chain manipulation, trace conversion, and numerical cross-checking.

## Current boundaries

- Spinor chains lack contractions, traces, and chain-to-bracket expansion
- Mandelstam elimination is algebraic only; context-declared momentum-conservation sets are not consumed yet
- Massive vector algebra is narrow; general vector contractions beyond unique metric-`epsv` index replacement, normalization, and polarization sums are not implemented
- There is no numerical kinematics engine
- Display formatting is intentionally small and does not try to be a full GiNaC LaTeX printer
- Labels are ordered lexicographically, so `"10"` sorts before `"2"`

## Minimal example

```cpp
#include <ginac/ginac.h>
#include <spinach/spinach.hpp>

#include <iostream>

int main() {
  using namespace spinach;

  auto expr = spa("1", "2") * spb("2", "1");
  auto reduced = simplify_spinor(expr);

  std::cout << format_latex(reduced) << '\n';
}
```

## Where to go next

- Start with [Getting Started](getting-started.md) to build and run the project.
- Read [Concepts](concepts.md) for the notation Spinach currently models.
- See [Examples](examples.md) for runnable C++ programs.
- Use the [Spinor API](reference/spinor-api.md) and [Simplification](reference/simplification.md) references while writing code.
