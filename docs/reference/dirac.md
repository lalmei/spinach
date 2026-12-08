# Closed fermion traces

The C++ API in `spinach/dirac.hpp` reduces an ordered word on one closed fermion line to an expanded `GiNaC::ex`, with tr(1) = 4. In a QGRAF workflow, first apply the Feynman rules to the diagram and read the numerator factors in their order around the fermion loop. Expand slashed momentum sums and propagator mass terms by linearity. Pass the resulting words and their commuting scalar coefficients to Spinach. A common scalar denominator can be applied to the returned expression.

## Words, indices and dimensions

Use `DiracKind::Slash` for a slashed momentum, `DiracKind::Index` for a gamma with a Lorentz index, and `DiracKind::Gamma5` with an empty label for γ₅. Momenta may be off shell. Within each word, a Lorentz index occurring once is free and one occurring twice is summed. Momentum and index labels occupy separate namespaces. The result can contain scalar products (`dot`), free momentum components (`indexed_momentum`), and metrics (`metric`).

The YAML below gives the trace of γ^μ slash(p) γ_μ slash(q), equal to 4(2−D) p·q.

```yaml
expression:
  dirac_trace:
    dimension: {symbol: D}
    word: [{gamma: mu}, {slash: p}, {gamma: mu}, {slash: q}]
```

Use `dimension: {add: [{number: 2}, {mul: [{number: -2}, {symbol: eps}]}]}` for the formal substitution D = 2−2ε. In dimensional regularization near four spacetime dimensions the full Dirac indices ordinarily have D = 4−2ε. The transverse subspace then has dimension 2−2ε. The reducer treats all summed indices in a word as belonging to the single dimension supplied by the caller.

## Gamma-five prescriptions

With `reduce_dirac_trace`, pairs of γ₅ anticommute through the D-dimensional generators and γ₅² = 1. An odd number of γ₅ factors raises an exception. With `reduce_dirac_trace_hv`, each γ₅ is represented by i slash(e₀) slash(e₁) slash(e₂) slash(e₃) in an oriented orthonormal physical four-frame of signature (+−−−). This retains the evanescent contributions and can return components along the supplied frame. In YAML, insert the scalar `gamma5` in the word and add `hv_frame: [e0, e1, e2, e3]` to select this prescription. The four-frame is part of the HV definition even if D is subsequently specialized as a formal expression. Expansion adds four slashes per γ₅ and can be expensive for long axial words.

## Collecting a sum of traces

Use `reduce_dirac_sum` with a vector of `WeightedTrace` terms, a common dimension, and an optional HV frame. Spinach adds the exact coefficients of identical ordered words and traces each surviving word once. For example, the contracted massive numerator `tr[γ^μ (slash(p) + m) γ_μ (slash(q) + m)]` expands into four words. The two terms linear in the mass have odd length and vanish. The other two give 4(2−D) p·q + 4D m².

```cpp
#include <spinach/dirac.hpp>
#include <spinach/tensor.hpp>

int main() {
    using namespace spinach;
    const GiNaC::symbol D("D"), m("m");
    const GammaFactor mu{DiracKind::Index, "mu"};
    const GammaFactor p{DiracKind::Slash, "p"}, q{DiracKind::Slash, "q"};

    const GiNaC::ex result = reduce_dirac_sum({
        {1,     {mu, p, mu, q}},
        {m,     {mu, p, mu}},
        {m,     {mu, mu, q}},
        {m * m, {mu, mu}},
    }, D);

    const GiNaC::ex expected = 4 * (2 - D) * dot("p", "q") + 4 * D * m * m;
    return (result - expected).expand().is_zero() ? 0 : 1;
}
```

The YAML equivalent accepts `terms` in place of `word`. For example, the two terms below cancel.

```yaml
expression:
  dirac_trace:
    dimension: D
    terms:
      - {coefficient: x, word: [{slash: p}, {slash: q}]}
      - {coefficient: {neg: x}, word: [{slash: p}, {slash: q}]}
```

## Input validation

Malformed words raise `std::invalid_argument`, including words whose coefficients cancel. Each Lorentz index can occur at most twice per word. Index and momentum labels must be nonempty and exclude commas. Momentum labels also exclude colons. An HV frame requires four distinct momentum labels in frame order, beginning with the timelike axis.

The implementation notes describe word grouping, signed pairings, native monomial collection, and conversion to a canonical GiNaC sum. [Closed Dirac traces in the internal design](internal-design.md#closed-dirac-traces)
