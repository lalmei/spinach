# Internal Design

This page describes implementation details that are useful for contributors. They are not part of the public API.

## GiNaC expressions as the substrate

Spinach returns `GiNaC::ex` from every public constructor. This keeps the library compatible with normal GiNaC workflows:

- arithmetic with `+`, `-`, `*`, `/`, and `pow`
- expansion and collection
- symbolic substitution
- expression traversal
- existing GiNaC output streams

The tradeoff is that Spinach must encode domain-specific objects in a way that can be recognized later.

## Interned symbols

The current implementation represents spinor objects as interned GiNaC symbols with names such as:

```text
__spinach_spa(1,2)
__spinach_spb(1,2)
__spinach_sij(1,2)
```

Interning matters because two GiNaC symbols with the same printed name are not necessarily the same symbolic object. `make_spinor_symbol` keeps a registry so repeated calls like `spa("1", "2")` return expressions backed by the same symbol object.

## Parsing Spinach symbols

The simplifier calls `parse_spinor_symbol` to recognize Spinach-owned symbols and recover:

- the object kind
- the first label
- the second label

Expressions that are not Spinach symbols are left alone.

## Simplifier shape

The simplifier has two layers:

- leaf simplification for one Spinach symbol
- recursive rebuilding for GiNaC containers

Leaf simplification handles local bracket and invariant rules. Recursive rebuilding walks supported GiNaC expression types, simplifies operands, and rebuilds the expression so GiNaC can perform ordinary algebraic cleanup.

## Why not custom GiNaC classes yet?

Custom GiNaC classes may become useful once Spinach needs richer printing, structured spinor chains, or metadata-carrying expressions. The first implementation avoids that complexity because the immediate goal is a stable build, a small public API, and regression-tested local simplification.

Moving to custom classes should be justified by a concrete need, such as:

- stable bracket pretty-printing
- avoiding string parsing for labels
- representing chain endpoints and insertions structurally
- attaching assumptions or kinematic contexts

## Contributor guidelines

When adding algebra rules:

- keep local, assumption-free rules separate from context-dependent rules
- add focused tests before broad examples
- prefer deterministic canonical forms
- document sign conventions next to the tests
- avoid changing internal symbol names unless migration is deliberate
