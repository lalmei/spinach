# Spinach

Spinach is a GiNaC-based symbolic algebra library for spinor-helicity calculations in C++.

The library represents helicity amplitudes as GiNaC expressions. You can combine symbolic spinor products and chains with GiNaC arithmetic, substitution, and printing.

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
- Bracket-to-Mandelstam conversion for integer powers in rational expressions
- Mandelstam elimination under explicit all-outgoing, massless momentum-conservation assumptions
- Ordered spinor chains, massless slash expansion with either starting chirality, and four-dimensional Dirac traces of massless slashes
- Closed fermion traces and weighted sums in symbolic dimension with off-shell slashes, free or summed Lorentz indices, and paired or HV γ₅. [Closed fermion traces](reference/dirac.md)
- Exact transversality for `dot(p, epsv(p, I, J, mu))`
- Unique metric contractions into explicit `epsv` Lorentz indices
- Context-dependent mass-shell reductions for `dot(p, p)`
- LaTeX-like display formatting for Spinach expressions

## Scope

The test suite checks bracket and invariant forms against exact rational four-point momenta. Open Dirac chains, contractions between separate traces, massive polarization sums, and a public numerical kinematics engine remain open. Labels follow lexicographic ordering, so `"10"` sorts before `"2"`. [Roadmap](development/roadmap.md)

## Minimal example

```cpp
#include <ginac/ginac.h>
#include <spinach/spinach.hpp>

#include <iostream>

int main() {
  using namespace spinach;

  auto expr = spa("1", "2") * spb("2", "1");
  auto reduced = to_mandelstam(expr);  // sij("1", "2")

  std::cout << format_latex(reduced) << '\n';
}
```

## Where to go next

- Start with [Getting Started](getting-started.md) to build and run the project.
- Read [Concepts](concepts.md) for the notation Spinach currently models.
- See [Examples](examples.md) for runnable C++ programs.
- Use the [Spinor API](reference/spinor-api.md) and [Simplification](reference/simplification.md) references while writing code.
