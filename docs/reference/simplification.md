# Simplification

Use:

```cpp
GiNaC::ex simplify_spinor(const GiNaC::ex& expr);
```

The simplifier recursively walks GiNaC expressions and simplifies supported spinor objects in sums, products, and powers.

The simplifier is deliberately assumption-free. It applies only local rules that are valid for the symbolic objects themselves and does not infer momentum conservation, masslessness declarations, or Schouten identities.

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

## Recursive behavior

The simplifier rebuilds supported GiNaC containers after simplifying their operands:

- `add`
- `mul`
- `power`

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

## Schouten boundary

The standard angle Schouten combination is not reduced today:

```text
<1 2><3 4> + <1 3><4 2> + <1 4><2 3>
```

This expression is included in the tests as a scope marker. When a Schouten simplifier is added, that test should be updated to check the new behavior explicitly.

## Not implemented

- Schouten identities
- Momentum conservation
- Full spinor-chain canonicalization
- Massive spinors
- Dimensional-regularization compatibility
- Global expression canonicalization beyond local bracket ordering
