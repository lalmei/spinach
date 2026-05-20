# Spinor API

All public API lives in the `spinach` namespace and is available from:

```cpp
#include <spinach/spinach.hpp>
```

For auto-generated reference pages extracted from header comments, see [C++ API (generated)](api/index.md).

## Brackets

```cpp
GiNaC::ex spa(const std::string& i, const std::string& j);
GiNaC::ex spa(const GiNaC::symbol& i, const GiNaC::symbol& j);
```

Constructs the symbolic angle bracket `<i j>`.

The function does not simplify by itself. Call `simplify_spinor` when you want canonical ordering or diagonal-zero rules:

```cpp
auto raw = spa("2", "1");
auto canonical = simplify_spinor(raw);  // -spa("1", "2")
```

```cpp
GiNaC::ex spb(const std::string& i, const std::string& j);
GiNaC::ex spb(const GiNaC::symbol& i, const GiNaC::symbol& j);
```

Constructs the symbolic square bracket `[i j]`.

As with angle brackets, square brackets are built as symbolic GiNaC expressions and simplified separately.

## Mandelstam invariants

```cpp
GiNaC::ex sij(const std::string& i, const std::string& j);
GiNaC::ex sij(const GiNaC::symbol& i, const GiNaC::symbol& j);
```

Constructs the symbolic Mandelstam invariant `s_{ij}`.

The simplifier canonicalizes `sij("j", "i")` to `sij("i", "j")` using lexicographic label ordering.

To rewrite bracket products into Mandelstam invariants, use `to_mandelstam` with the convention `s_{ij} = \langle ij\rangle[ji]`:

```cpp
auto mandelstam = to_mandelstam(spa("1", "2") * spb("2", "1"));  // sij("1", "2")
```

See [Simplification](simplification.md#bracket-to-mandelstam-conversion) for details.

## Spinor chains

```cpp
GiNaC::ex spinor_chain(const std::vector<std::string>& labels);
```

Creates a symbolic placeholder for a spinor chain. This is deliberately minimal; chain sorting, contraction, trace conversion, and chain-to-spinor expansion are future features.

The current placeholder is intentionally opaque to the simplifier. This means it can participate in larger expressions while bracket factors around it still simplify:

```cpp
auto chain = spinor_chain({"1", "P", "2"});
auto expr = chain * spa("2", "1");
auto reduced = simplify_spinor(expr);  // -chain * spa("1", "2")
```

## Representation note

Spinach currently represents these objects as interned GiNaC symbols with internal names. The registry is important because GiNaC symbols with the same printed name are not automatically the same symbolic object.

The internal names are not part of the public API. Code should construct objects through `spa`, `spb`, `sij`, and `spinor_chain`, not by spelling the internal symbol names directly.

## Equality

Use GiNaC equality checks after simplification:

```cpp
auto lhs = simplify_spinor(spa("2", "1"));
auto rhs = -spa("1", "2");

if (lhs.is_equal(rhs)) {
  // equal
}
```

Avoid comparing printed strings, because printing is not a stable serialization format.
