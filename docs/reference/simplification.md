# Simplification

Use:

```cpp
GiNaC::ex simplify_spinor(const GiNaC::ex& expr);
```

The simplifier recursively walks GiNaC expressions and simplifies supported spinor objects in sums, products, and powers.

For explicit kinematic assumptions, use:

```cpp
GiNaC::ex simplify_spinor(const GiNaC::ex& expr,
                          const KinematicContext& context);
```

This overload first applies the default simplifier, then applies conservative rules that require user-declared assumptions.

## Implemented rules

Angle brackets:

```text
spa(i, i) -> 0
spa(j, i) -> -spa(i, j) when i sorts before j
```

Square brackets:

```text
spb(i, i) -> 0
spb(j, i) -> -spb(i, j) when i sorts before j
```

Mandelstam invariants:

```text
sij(i, i) -> 0
sij(j, i) -> sij(i, j) when i sorts before j
```

Massive spinor brackets:

```text
mspa(p, I, p, J) -> -mass(p) * lg_eps(I, J)
mspb(p, I, p, J) ->  mass(p) * lg_eps(I, J)
mspa(q, J, p, I) -> -mspa(p, I, q, J) when p:I sorts before q:J
mspb(q, J, p, I) -> -mspb(p, I, q, J) when p:I sorts before q:J
```

The diagonal same-label cases reduce to zero through `lg_eps(I, I) -> 0`.

Little-group and massive-vector objects:

```text
lg_eps(I, I) -> 0
lg_eps(J, I) -> -lg_eps(I, J) when I sorts before J
epsv(p, J, I, mu) -> epsv(p, I, J, mu) when I sorts before J
```

Lorentz dot products and metric tensors:

```text
dot(b, a) -> dot(a, b) when a's canonical operand key sorts before b's
metric(nu, mu) -> metric(mu, nu) when mu sorts before nu
dot(p, epsv(p, I, J, mu)) -> 0
dot(epsv(p, I, J, mu), p) -> 0
metric(mu, nu) * epsv(p, I, J, nu) -> epsv(p, I, J, mu)
metric(mu, nu) * epsv(p, I, J, mu) -> epsv(p, I, J, nu)
```

The metric and its vector must be top-level factors of the same product. The contracted index must occur exactly once outside the metric and the replacement index must be free. Spinach checks the remaining factors for explicit Lorentz labels, including those inside powers, sums, and gamma chains. Indices bound inside a scalar `dot` are local to it. A product containing a native `GiNaC::indexed` object keeps its metric because the native index space has no declared mapping to Spinach labels.

`dot(p, p)` does not reduce by default. Bare momentum labels do not carry mass-shell assumptions. `metric(mu, mu)` also remains symbolic; Spinach does not apply dimension-dependent traces.

Context-dependent mass-shell rules:

```text
dot(p, p) -> 0 when p is declared massless in KinematicContext
dot(p, p) -> mass(p)^2 when p is declared massive in KinematicContext
```

These rules are only applied by `simplify_spinor(expr, context)`, not by the default `simplify_spinor(expr)`.

For an endpoint-only chain, equal labels give zero and reversing the endpoints changes the sign. Chains with insertions retain their orientation and segment order, including repeated gamma indices. Use `expand_massless_chain` to supply a left chirality and factor a massless slash chain. [Chain API](spinor-api.md#spinor-chains)

## Schouten identities

For four distinct labels, the standard angle and square bracket Schouten relations are applied in sums. For sorted labels `a < b < c < d`:

```text
<a b><c d> + <a c><d b> + <a d><b c> = 0
[a b][c d] + [a c][d b] + [a d][b c] = 0
```

Example:

```cpp
auto expr = spa("1", "2") * spa("3", "4") +
            spa("1", "3") * spa("4", "2") +
            spa("1", "4") * spa("2", "3");
simplify_spinor(expr) == 0
```

The same reduction applies to the corresponding square-bracket combination.

## Momentum conservation

For a declared all-outgoing set whose momenta sum to zero, the sum of `sij(i,j)` over its members `j` vanishes for each explicitly massless momentum `i`. This includes massless spectators outside the set. Each declaration needs at least two distinct, nonempty labels, all explicitly massless. The context-aware simplifier solves eligible declarations together and uses lexicographic label-pair order to choose a common basis. It substitutes these relations into the whole expression, including products and denominators. If the declared relations make a denominator exactly zero, GiNaC raises a pole exception.

```cpp
KinematicContext event;
for (auto leg : {"1", "2", "3", "4"}) event.assume_massless(leg);
event.assume_momentum_conservation({"1", "2", "3", "4"});

auto sum = sij("1", "2") + sij("1", "3");
simplify_spinor(sum)                         // s12 + s13
simplify_spinor(sum + sij("1", "4"), event)  // 0
simplify_spinor(sij("1", "2"), event)        // s34
```

An undeclared set, or a declaration that includes a massive or unknown member, supplies no relation. A label with unknown or nonzero mass also stays outside the set of projection momenta.

## Recursive behavior

The simplifier rebuilds supported GiNaC containers after simplifying their operands:

- `add`
- `mul`
- `power`

For sums, the simplifier applies the angle and square Schouten relations. If a combination cancels, a remaining constant or rational term keeps its value.

## Signs in products and powers

Canonicalization introduces signs for reversed angle and square brackets:

```cpp
simplify_spinor(spa("2", "1")) == -spa("1", "2")
```

In products, signs multiply normally:

```cpp
simplify_spinor(spa("2", "1") * spb("3", "1"))
// spa("1", "2") * spb("1", "3")
```

For powers, GiNaC handles the algebra after the base is simplified:

```cpp
simplify_spinor(pow(spa("2", "1"), 2))
// pow(spa("1", "2"), 2)
```

Reciprocal factors are represented by GiNaC as powers with negative exponents, so denominator terms are canonicalized by the same logic.

## Idempotence

For the currently implemented rules, simplification is expected to be idempotent:

```cpp
auto once = simplify_spinor(expr);
auto twice = simplify_spinor(once);
```

`once` and `twice` should compare equal with `is_equal`. This is covered by tests and is important for future pipeline-style simplifiers.

## Bracket to Mandelstam conversion

Use `to_mandelstam` when a product should be written with Mandelstam invariants instead of explicit brackets:

```cpp
GiNaC::ex to_mandelstam(const GiNaC::ex& expr);
```

Convention (massless external labels):

```text
s_ij = <i j>[j i]
```

Examples:

```cpp
to_mandelstam(spa("1", "2") * spb("2", "1")) == sij("1", "2")
```

Multiple bracket pairs in a single product are all converted:

```cpp
to_mandelstam(spa("1", "2") * spb("2", "1") * spa("3", "4") * spb("4", "3"))
// sij("1", "2") * sij("3", "4")
```

Non-bracket factors (symbolic or numeric) are preserved as coefficients:

```cpp
to_mandelstam(spa("1", "2") * spb("2", "1") * spa("3", "4"))
// sij("1", "2") * spa("3", "4")
```

Sums are handled term-by-term:

```cpp
to_mandelstam(spa("1", "2") * spb("2", "1") + spa("1", "3") * spb("3", "1"))
// sij("1", "2") + sij("1", "3")
```

For integer powers, each matched pair contributes one invariant in the numerator or denominator. Any excess power stays on its original bracket.

```cpp
auto a = spa("1", "2");
auto b = spb("2", "1");
to_mandelstam(GiNaC::pow(a, 3) * GiNaC::pow(b, 2))  // a * s12^2
to_mandelstam(1 / (GiNaC::pow(a, 2) * b))            // 1 / (a * s12)
```

An angle bracket in the numerator and a square bracket in the denominator do not form a pair. The rule requires reversed label order and integer multiplicities. Equal-order factors such as `spa("1","2") * spb("1","2")` stay symbolic. Call this explicit conversion on the original oriented brackets before using `simplify_spinor` for Schouten or contextual conservation identities.

## Further algebra

For gamma-matrix contractions on a closed fermion line in symbolic dimension, use the [Dirac trace reducer](dirac.md). Open Dirac chains, contractions between separate traces, and massive polarization sums remain open. [Roadmap](../development/roadmap.md)
