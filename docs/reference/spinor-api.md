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

## Massive spinor and vector objects

```cpp
GiNaC::ex mspa(const std::string& p, const std::string& I,
               const std::string& q, const std::string& J);
GiNaC::ex mspb(const std::string& p, const std::string& I,
               const std::string& q, const std::string& J);
GiNaC::ex mass(const std::string& momentum);
GiNaC::ex lg_eps(const std::string& first, const std::string& second);
GiNaC::ex epsv(const std::string& momentum,
               const std::string& first_little_group,
               const std::string& second_little_group,
               const std::string& lorentz_index);
```

These constructors represent massive spinor-helicity building blocks:

```cpp
auto angle = mspa("p", "I", "q", "J");   // <p^I q^J>
auto square = mspb("p", "I", "q", "J");  // [p^I q^J]
auto vector = epsv("p", "I", "J", "mu"); // epsilon^mu_{p,IJ}
```

The simplifier applies only local canonicalization for these objects:

- same-momentum massive spinor labels contract using `mspa(p,I,p,J) -> -mass(p) * lg_eps(I,J)` and `mspb(p,I,p,J) -> mass(p) * lg_eps(I,J)`
- swapping the two full massive spinor labels flips the sign
- `lg_eps` is antisymmetric and diagonal entries reduce to zero
- `epsv` is symmetric in its two little-group indices

Other mass-dependent identities, normalization, polarization sums, and conversions between vector polarizations and spinor chains are not implemented yet.

Parser helpers are available for tooling:

```cpp
std::optional<MassiveSpinorBracket> parse_massive_spinor_bracket(const GiNaC::ex& expr);
std::optional<std::string> parse_mass(const GiNaC::ex& expr);
std::optional<std::pair<std::string, std::string>> parse_lg_eps(const GiNaC::ex& expr);
std::optional<MassiveVector> parse_massive_vector(const GiNaC::ex& expr);
```

## Lorentz dot products and metrics

```cpp
GiNaC::ex dot(const std::string& first, const std::string& second);
GiNaC::ex dot(const LorentzOperand& first, const LorentzOperand& second);
GiNaC::ex dot(const std::string& momentum, const GiNaC::ex& vector);
GiNaC::ex dot(const GiNaC::ex& vector, const std::string& momentum);
GiNaC::ex dot(const GiNaC::ex& first, const GiNaC::ex& second);
GiNaC::ex metric(const std::string& first, const std::string& second);
```

`dot` represents a scalar Lorentz contraction. Momentum labels can be passed as strings. The `GiNaC::ex` overloads currently accept supported Spinach vector objects such as `epsv(...)`. Spinach does not expose a separate public indexed-momentum vector constructor yet; bare momentum labels are only used as dot-product operands.

```cpp
auto pq = dot("p", "q");
auto transverse = dot("p", epsv("p", "I", "J", "mu"));
auto metric_tensor = metric("mu", "nu");
auto raised = metric("mu", "nu") * epsv("p", "I", "J", "nu");
```

The simplifier canonicalizes dot products and metric tensors symmetrically. It does not reduce `dot("p", "p")`, because Spinach has no default mass-shell assumption for a bare momentum label.

The implemented vector identities are exact massive-vector transversality and narrow metric contraction into explicit `epsv` indices:

```cpp
simplify_spinor(dot("p", epsv("p", "I", "J", "mu"))) == 0
simplify_spinor(metric("mu", "nu") * epsv("p", "I", "J", "nu")) ==
    epsv("p", "I", "J", "mu")
```

Metric contraction only fires when the matched index appears once outside the metric and the replacement index is otherwise free. Diagonal metrics, vector-vector contractions, normalization identities, `epsv` dot `epsv` reductions, and polarization sums are still future work.

Parser helpers are available for tooling:

```cpp
LorentzOperand momentum_operand(const std::string& label);
std::optional<LorentzDot> parse_dot(const GiNaC::ex& expr);
std::optional<LorentzOperand> parse_lorentz_operand(const GiNaC::ex& expr);
std::optional<MetricTensor> parse_metric(const GiNaC::ex& expr);
```

## Kinematic contexts

```cpp
class KinematicContext;

KinematicContext& KinematicContext::assume_massless(const std::string& label);
KinematicContext& KinematicContext::assume_massive(const std::string& label);
KinematicContext& KinematicContext::assume_momentum_conservation(
    const std::vector<std::string>& labels);

bool KinematicContext::is_massless(const std::string& label) const;
bool KinematicContext::is_massive(const std::string& label) const;
const std::set<std::string>& KinematicContext::massless_labels() const;
const std::set<std::string>& KinematicContext::massive_labels() const;
const std::vector<std::vector<std::string>>&
KinematicContext::momentum_conservation_sets() const;
```

`KinematicContext` is the opt-in place for assumptions that are not safe as global simplification rules:

```cpp
KinematicContext context;
context.assume_massless("p").assume_massive("q");
```

Use the context-aware simplifier overload to apply those assumptions:

```cpp
GiNaC::ex simplify_spinor(const GiNaC::ex& expr,
                          const KinematicContext& context);
```

Currently implemented context-dependent rules:

- `dot(p,p) -> 0` when `p` is declared massless
- `dot(p,p) -> mass(p)^2` when `p` is declared massive

Momentum-conservation declarations are stored but are not yet consumed by a context-aware elimination pass.

## Representation note

Spinach currently represents these objects as interned GiNaC symbols with internal names. The registry is important because GiNaC symbols with the same printed name are not automatically the same symbolic object.

The internal names are not part of the public API. Code should construct objects through `spa`, `spb`, `sij`, chain helpers, massive-object helpers, tensor helpers, and kinematic contexts, not by spelling the internal symbol names directly.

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
