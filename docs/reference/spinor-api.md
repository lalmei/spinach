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
GiNaC::ex chain(const std::string& left, const std::string& right);
GiNaC::ex chain_slash(const std::string& left, const std::string& momentum,
                      const std::string& right);
GiNaC::ex chain_gamma(const std::string& left,
                      const std::vector<std::string>& gamma_indices,
                      const std::string& right);
GiNaC::ex spinor_chain(const std::vector<std::string>& labels);
GiNaC::ex make_spinor_chain(const SpinorChain& chain);
std::optional<SpinorChain> parse_spinor_chain(const GiNaC::ex& expr);
```

Construct symbolic spinor chains with structured slash and gamma insertions between endpoint labels. `spinor_chain({"i", ..., "j"})` remains sugar for a chain whose middle labels are slash insertions.

The simplifier canonicalizes chains deterministically:

```cpp
auto chain = chain_slash("1", "P", "2");
auto expr = chain * spa("2", "1");
auto reduced = simplify_spinor(expr);  // -chain * spa("1", "2")
```

Sign conventions:

- `chain(j|...|i) -> -chain(i|...|j)` when `j` sorts after `i` lexicographically
- contiguous gamma insertions anticommute: `γ^ν γ^μ -> -γ^μ γ^ν` when `μ` sorts before `ν`

Legacy pipe-encoded chains such as `spinor_chain({"1", "P", "2"})` and old interned names still parse and simplify to the new structured encoding.

Contractions, traces, and chain-to-bracket expansion are future features.

## Representation note

Spinach currently represents these objects as interned GiNaC symbols with internal names. The registry is important because GiNaC symbols with the same printed name are not automatically the same symbolic object.

The internal names are not part of the public API. Code should construct objects through `spa`, `spb`, `sij`, and `spinor_chain`, not by spelling the internal symbol names directly.

## Formatting

```cpp
std::string format_latex(const GiNaC::ex& expr);
```

Formats Spinach expressions in a LaTeX-like spinor notation:

```cpp
auto expr = simplify_spinor(spa("1", "2") * spb("2", "1"));
std::cout << format_latex(expr) << '\n';
```

The output is:

```text
-\langle 1\,2\rangle [1\,2]
```

The formatter is meant for display, documentation, and CLI output. Use GiNaC expressions themselves for algebraic equality and transformations.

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
