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

Spinor chains represent contracted structures such as:

```text
<i|p|j>
<i|γ^μ|j>
<i|γ^μ p̸ γ^ν|j>
```

Structured chains are built with explicit segment types:

```cpp
chain("i", "j");                              // endpoint-only
chain_slash("i", "P", "j");                   // single slash insertion
chain_gamma("i", {"mu", "nu"}, "j");          // gamma insertions
spinor_chain({"i", "P", "j"});                // sugar for slash-only chains
```

The simplifier canonicalizes endpoint order and contiguous gamma insertions. Endpoint reversal flips the sign; adjacent gamma matrices anticommute within each contiguous run. Contractions, traces, and chain-to-bracket expansion are not implemented yet.

## Canonical ordering

Spinach canonicalizes labels using lexicographic string ordering. For example:

```cpp
simplify_spinor(spa("2", "1")) == -spa("1", "2")
```

This is simple and deterministic, but it is not a physics-aware particle ordering system. If numeric particle labels are used, prefer zero-padded strings such as `"01"`, `"02"`, ..., `"10"` when lexicographic ordering matters.

## Scope of simplification

Spinach applies local bracket rules, Schouten reductions on four-label bilinears, and linear Mandelstam elimination in sums when enough labels are present. It does not know about a complete kinematic setup, declared masslessness, reference spinors, or generated phase-space points.

That distinction is deliberate: the current simplifier should stay reliable without global assumptions, while future assumption-aware layers can build on top of it.
