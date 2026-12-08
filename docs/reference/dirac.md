# Closed fermion traces

The C++ API in `spinach/dirac.hpp` reduces an ordered word on one fermion line. It normalizes the trace of the identity to four. A Lorentz index occurring once is free and one occurring twice is summed. A slash can carry an off-shell momentum. Expand momentum sums and propagator mass terms by linearity and combine trace results with their coefficients. Denominators factor out.

The YAML below gives the trace of γ^μ slash(p) γ_μ slash(q), equal to 4(2−D) p·q.

```yaml
expression:
  dirac_trace:
    dimension: {symbol: D}
    word: [{gamma: mu}, {slash: p}, {gamma: mu}, {slash: q}]
```

Use `dimension: {add: [{number: 2}, {mul: [{number: -2}, {symbol: eps}]}]}` for the formal substitution D = 2−2ε. In dimensional regularization near four spacetime dimensions the full Dirac indices ordinarily have D = 4−2ε. The transverse subspace then has dimension 2−2ε. The reducer treats all summed indices in a word as belonging to the single dimension supplied by the caller.

With `reduce_dirac_trace`, pairs of γ₅ anticommute through the D-dimensional generators and γ₅² = 1. An odd number of γ₅ factors raises an exception. With `reduce_dirac_trace_hv`, each γ₅ is represented by i slash(e₀) slash(e₁) slash(e₂) slash(e₃) in an oriented orthonormal physical four-frame of signature (+−−−). This retains the evanescent contributions and can return components along the supplied frame. In YAML, insert the scalar `gamma5` in the word and add `hv_frame: [e0, e1, e2, e3]` to select this prescription. The four-frame is part of the HV definition even if D is subsequently specialized as a formal expression. Expansion adds four slashes per γ₅ and can be expensive for long axial words.

## Collecting a sum of traces

Use `reduce_dirac_sum` with a vector of `WeightedTrace` terms, a common dimension, and an optional HV frame. Spinach adds the exact coefficients of identical ordered words and traces each surviving word once. The YAML equivalent accepts `terms` in place of `word`. For example, the two terms below cancel.

```yaml
expression:
  dirac_trace:
    dimension: D
    terms:
      - {coefficient: x, word: [{slash: p}, {slash: q}]}
      - {coefficient: {neg: x}, word: [{slash: p}, {slash: q}]}
```
