# Simplification

Use:

```cpp
GiNaC::ex simplify_spinor(const GiNaC::ex& expr);
```

The simplifier recursively walks GiNaC expressions and simplifies supported spinor objects in sums, products, and powers.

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

Example:

```cpp
to_mandelstam(spa("1", "2") * spb("2", "1")) == sij("1", "2")
```

The helper matches `spa(i,j) * spb(j,i)` and the same labels with factors in either order. Products such as `spa("1","2") * spb("3","1")` or `spa("1","2") * spb("1","2")` are left unchanged. Numeric coefficients are preserved. The pass is recursive over sums, products, and powers but does not apply Schouten identities or momentum-conservation elimination; run `simplify_spinor` afterward if needed.

`to_mandelstam` is opt-in and is not part of `simplify_spinor` by default.

## Not implemented

- Assumption-aware momentum-conservation contexts
- Chain contractions, traces, and chain-to-bracket expansion
- Massive spinors
- Dimensional-regularization compatibility
- Global expression canonicalization beyond the current bracket, Schouten, and Mandelstam rules
