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

The metric contraction rules are product-level rules for supported explicit vector operands. They only fire when the contracted index appears exactly once outside the metric and the replacement index is otherwise free. This keeps products with potential vector-vector contractions or repeated-index ambiguities symbolic.

`dot(p, p)` does not reduce by default. Bare momentum labels do not carry mass-shell assumptions. `metric(mu, mu)` also remains symbolic; Spinach does not apply dimension-dependent traces.

Context-dependent mass-shell rules:

```text
dot(p, p) -> 0 when p is declared massless in KinematicContext
dot(p, p) -> mass(p)^2 when p is declared massive in KinematicContext
```

These rules are only applied by `simplify_spinor(expr, context)`, not by the default `simplify_spinor(expr)`.

Spinor chains:

```text
chain(j|...|i) -> -chain(i|...|j) when j sorts after i
γ^ν γ^μ -> -γ^μ γ^ν within each contiguous gamma run when μ sorts before ν
```

Sign note: endpoint reversal also reverses the segment list. Gamma sorting applies only within contiguous gamma runs; slash and gamma segments are not reordered relative to each other.

## Schouten identities

For four distinct labels, the standard angle and square bracket Schouten relations are applied in sums. For sorted labels `a < b < c < d`:

```text
<a b><c d> + <a c><d b> + <a d><b c> = 0
[b a][c d] + [b c][d a] + [b d][c a] = 0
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

In sums that contain Mandelstam invariants with at least three distinct labels, Spinach eliminates redundant `sij` coefficients using linear momentum-conservation relations among the invariants.

This is an algebraic reduction on the symbolic `sij` variables. It does not require a declared momentum-conservation context or external kinematic data.

Massive and tensor symbols do not introduce labels into this massless Mandelstam elimination pass. `KinematicContext` can record momentum-conservation declarations, but a context-aware Mandelstam elimination pass has not been implemented yet.

## Recursive behavior

The simplifier rebuilds supported GiNaC containers after simplifying their operands:

- `add`
- `mul`
- `power`

For sums, it then applies Schouten reduction and Mandelstam elimination before returning the result.

This is enough for the current examples and tests, including products, sums, powers, and reciprocal factors.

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

Products such as `spa("1","2") * spb("3","1")` or `spa("1","2") * spb("1","2")` are left unchanged because the labels do not satisfy `spa(i,j) * spb(j,i)`. The pass is recursive over sums, products, and powers but does not apply Schouten identities or momentum-conservation elimination; run `simplify_spinor` afterward if needed.

`to_mandelstam` is opt-in and is not part of `simplify_spinor` by default.

## Not implemented

- Context-aware momentum-conservation elimination
- Chain contractions, traces, and chain-to-bracket expansion
- Other massive spinor identities, general vector contractions beyond unique metric-`epsv` index replacement, normalization, and polarization sums
- Dimensional-regularization compatibility
- Global expression canonicalization beyond the current bracket, Schouten, and Mandelstam rules
