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

is available through `to_mandelstam(expr)`, which rewrites products containing `spa(i,j) * spb(j,i)` pairs (in any factor order) to `sij(i,j)`. Multiple pairs in a single product are all converted, and non-bracket factors are preserved as coefficients. Call `simplify_spinor` afterward for canonical Mandelstam ordering. Bracket antisymmetry alone does not perform this rewrite.

```cpp
to_mandelstam(spa("1", "2") * spb("2", "1"))  // sij("1", "2")

to_mandelstam(spa("1", "2") * spb("2", "1") * spa("3", "4"))
// sij("1", "2") * spa("3", "4")

to_mandelstam(spa("1", "2") * spb("2", "1") + spa("1", "3") * spb("3", "1"))
// sij("1", "2") + sij("1", "3")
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

## Massive building blocks

Massive spinor-helicity expressions carry an additional little-group index. Spinach represents these objects explicitly:

```cpp
mspa("p", "I", "q", "J")       // <p^I q^J>
mspb("p", "I", "q", "J")       // [p^I q^J]
mass("p")                      // m_p
lg_eps("I", "J")               // epsilon^{IJ}
epsv("p", "I", "J", "mu")      // epsilon^mu_{p,IJ}
```

Spinach uses the local massive-spinor convention:

```text
<p^I p^J> = -m_p epsilon^{IJ}
[p^I p^J] =  m_p epsilon^{IJ}
```

`epsv` stores a vector polarization label with an explicit Lorentz index and a symmetric little-group index pair. `simplify_spinor` canonicalizes the little-group index order.

## Lorentz tensor objects

Spinach represents scalar Lorentz contractions and metric tensors with:

```cpp
dot("p", "q")                         // p dot q
metric("mu", "nu")                    // g^{mu nu}
dot("p", epsv("p", "I", "J", "mu"))  // p dot epsilon_p^{IJ}
metric("mu", "nu") * epsv("p", "I", "J", "nu")
```

The current tensor layer is deliberately conservative. `dot(a, b)` and `metric(mu, nu)` are symmetric under argument exchange, but no mass-shell assumptions are applied:

```cpp
simplify_spinor(dot("q", "p")) == dot("p", "q")
simplify_spinor(dot("p", "p")) == dot("p", "p")
simplify_spinor(metric("nu", "mu")) == metric("mu", "nu")
```

Metrics can also contract into a supported explicit vector index when the contraction is unique:

```cpp
simplify_spinor(metric("mu", "nu") * epsv("p", "I", "J", "nu"))
// epsv("p", "I", "J", "mu")
```

This rule is intentionally narrow. It does not fire for diagonal metrics such as `metric("mu", "mu")`, and it leaves ambiguous products symbolic when another explicit tensor factor already uses the replacement index.

The one implemented vector identity is exact massive-vector transversality:

```cpp
simplify_spinor(dot("p", epsv("p", "I", "J", "mu"))) == 0
```

This rule only fires when the momentum label matches the `epsv` momentum label. Spinach does not yet apply vector normalization, vector-vector contraction identities, `epsv` dot `epsv` reductions, or polarization sums.

## Kinematic contexts

The default simplifier avoids mass-shell assumptions for bare momentum labels. To opt in to context-dependent rules, build a `KinematicContext` and pass it to the context-aware simplifier overload:

```cpp
KinematicContext context;
context.assume_massless("p").assume_massive("q");

simplify_spinor(dot("p", "p"), context)  // 0
simplify_spinor(dot("q", "q"), context)  // mass("q")^2
```

Momentum-conservation declarations can also be recorded:

```cpp
context.assume_momentum_conservation({"p", "q", "r"});
```

This first context layer stores momentum-conservation information for future assumption-aware passes. It does not change the current default Mandelstam elimination behavior yet.

## Canonical ordering

Spinach canonicalizes labels using lexicographic string ordering. For example:

```cpp
simplify_spinor(spa("2", "1")) == -spa("1", "2")
```

This is simple and deterministic, but it is not a physics-aware particle ordering system. If numeric particle labels are used, prefer zero-padded strings such as `"01"`, `"02"`, ..., `"10"` when lexicographic ordering matters.

## Scope of simplification

Spinach applies local bracket rules, Schouten reductions on four-label bilinears, and linear Mandelstam elimination in sums when enough labels are present. It also applies local canonicalization for massive brackets, little-group epsilon tensors, massive-vector little-group index order, Lorentz dot products, metric tensors, and unique metric contractions into explicit `epsv` indices. Context-dependent mass-shell reductions require an explicit `KinematicContext`. Spinach still does not know about reference spinors, polarization bases, or generated phase-space points.

That distinction is deliberate: the current simplifier should stay reliable without global assumptions, while future assumption-aware layers can build on top of it.
