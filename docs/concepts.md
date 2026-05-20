# Concepts

This page defines the small piece of spinor-helicity notation that Spinach currently models.

## Spinor products

For massless four-dimensional kinematics, momenta can be represented by spinors. The two basic contractions are written as angle and square brackets:

```text
<i j>
[i j]
```

Spinach exposes these as:

```cpp
spa("i", "j")  // <i j>
spb("i", "j")  // [i j]
```

Both products are antisymmetric:

```text
<i j> = -<j i>
[i j] = -[j i]
```

This also implies:

```text
<i i> = 0
[i i] = 0
```

Spinach implements these local rules today.

## Mandelstam invariants

For massless external labels, a two-particle Mandelstam invariant is commonly written as:

```text
s_ij
```

Spinach exposes this as:

```cpp
sij("i", "j")
```

The current simplifier treats it as symmetric:

```text
s_ij = s_ji
s_ii = 0
```

The massless relation

```text
s_ij = <i j>[j i]
```

is available through `to_mandelstam(expr)`, which rewrites products `spa(i,j) * spb(j,i)` (in either factor order) to `sij(i,j)`. Call `simplify_spinor` afterward for canonical Mandelstam ordering. Bracket antisymmetry alone does not perform this rewrite.

```cpp
to_mandelstam(spa("1", "2") * spb("2", "1"))  // sij("1", "2")
```

## Spinor chains

Spinor chains represent longer contracted structures such as:

```text
<i|p + q|j]
```

Current support is only a symbolic placeholder:

```cpp
spinor_chain({"i", "p+q", "j"})
```

The placeholder is useful for testing recursive simplification around chains, but it does not yet implement chain sorting, contractions, traces, or momentum conservation.

## Canonical ordering

Spinach canonicalizes labels using lexicographic string ordering. For example:

```cpp
simplify_spinor(spa("2", "1")) == -spa("1", "2")
```

This is simple and deterministic, but it is not a physics-aware particle ordering system. If numeric particle labels are used, prefer zero-padded strings such as `"01"`, `"02"`, ..., `"10"` when lexicographic ordering matters.

## Scope of simplification

Spinach currently performs local algebraic simplification. It does not know about a complete kinematic setup, declared masslessness, momentum conservation, reference spinors, or generated phase-space points.

That distinction is deliberate: local simplification should be reliable without global assumptions, while future assumption-aware simplifiers can be built as separate layers.
