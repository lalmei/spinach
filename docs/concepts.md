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

is available through `to_mandelstam(expr)`. It pairs oppositely ordered angle and square brackets on the same side of a fraction. Each pair contributes one power of the canonical invariant. Extra brackets and coefficients keep their multiplicities.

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
⟨i|p̸|j]
[i|p̸|j⟩
⟨i|γ^μ p̸ γ^ν|j]
```

Structured chains are built with explicit segment types:

```cpp
chain("i", "j");                              // endpoint-only
chain_slash("i", "P", "j");                   // single slash insertion
chain_gamma("i", {"mu", "nu"}, "j");          // gamma insertions
spinor_chain({"i", "P", "j"});                // sugar for slash-only chains
```

An endpoint-only chain is antisymmetric. Once a chain has an insertion, the simplifier preserves its orientation and the order of all slashes and gamma matrices. A gamma exchange would in general introduce a metric term through the Clifford algebra.

To expand a slash chain, supply its left chirality and treat every label as a single four-dimensional massless momentum. Each insertion changes the bracket type.

```cpp
expand_massless_chain(chain_slash("i", "p", "j"), ChainChirality::Angle)
// spa("i", "p") * spb("p", "j")
```

The corresponding Dirac trace sums the two possible chiral cycles for even numbers of slashes. [Chain API](reference/spinor-api.md#spinor-chains)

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

The metric and vector must be factors of the same product. A repeated index elsewhere, including on a gamma insertion or inside a power, can make the contraction ambiguous. Those products and diagonal metrics stay symbolic.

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

For massless scattering, declare the complete set of all-outgoing momenta whose sum is zero. In this four-leg example, conservation gives `s12 = s34`.

```cpp
KinematicContext event;
for (auto leg : {"1", "2", "3", "4"}) event.assume_massless(leg);
event.assume_momentum_conservation({"1", "2", "3", "4"});

simplify_spinor(sij("1", "2") - sij("3", "4"), event)  // 0
```

The context-free overload keeps the two invariants independent. The context-aware overload also leaves the relation unused if a member has unknown mass or is massive.

## Canonical ordering

Spinach canonicalizes labels using lexicographic string ordering. For example:

```cpp
simplify_spinor(spa("2", "1")) == -spa("1", "2")
```

This is simple and deterministic, but it is not a physics-aware particle ordering system. If numeric particle labels are used, prefer zero-padded strings such as `"01"`, `"02"`, ..., `"10"` when lexicographic ordering matters.

## Scope of simplification

The default simplifier handles bracket symmetry, Schouten identities, and local tensor and chain rules. Use a kinematic context for diagonal mass-shell reductions and conserved Mandelstam relations. Bracket-pair conversion, massless chain expansion, and slash traces each have a dedicated function. [Simplification reference](reference/simplification.md)
