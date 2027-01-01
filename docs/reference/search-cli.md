# Search and verify

`spinach search input.yaml` reduces a massless rational spinor expression and prints one JSON object. The object includes the resulting expression tree, a replayable derivation, the stopping condition, search counters, and expression size measurements.

Search input uses the expression tree format accepted by the expression codec. A document may put the expression under `expression` and provide domain restrictions in `nonzero`. Nonpositive powers in the original YAML expression also add their bases to the proof domain, including powers that GiNaC cancels while parsing. The optional `kinematics` map accepts massless labels and momentum conservation sets. A wrapped document accepts each of `expression`, `nonzero`, `kinematics`, `format` and `simplify` at most once. The last two are evaluation settings ignored by search. Duplicate kinematics keys and unknown fields are rejected. Search rejects declared massive momenta and operators outside rational numbers, brackets, sums, products, powers, and negation.

For example, this document describes a guarded rational expression.

```yaml
expression:
  mul:
    - spa: ["1", "2"]
    - pow:
        - spa: ["1", "3"]
        - number: "-1"
nonzero:
  - spa: ["1", "3"]
```

The command accepts these optional bounds.

```text
spinach search input.yaml [--explore] [--budget N] [--depth N] [--growth N] [--seed N]
```

Exploration is disabled by default. `--budget` limits attempted local rewrites. `--depth` limits the number of local identities in a path. `--growth` sets the allowed increase in term count. `--seed` selects reproducible tie breaking. The default values are 2000 candidates, depth 16, growth 2, and seed 0.

Save the complete JSON output to a file and verify it against the original input.

```sh
spinach search input.yaml --explore > proof.json
spinach verify input.yaml proof.json
```

Verification rebuilds the trusted source and domain from `input.yaml`. It checks the encoded endpoint and replays every equation in order. A successful check prints `verified`. The verifier recomputes both term counts and output size. The run counters and termination string describe the solver and are outside the mathematical certificate. Search output records the actual stopping condition and does not claim a global optimum.

Try the [published plateau](https://github.com/lalmei/spinach/blob/main/examples/search.yaml), adapted from [Heinrich, Xu and Zhang, Section 4.2](https://arxiv.org/abs/2612.37832) under the [upstream MIT license](https://github.com/zhang1739331757-ai/1_spinor_mcts/blob/2a1e426c706b95df1b1bfe36ece6131b48cc88ed/LICENSE).

```sh
build/spinach search examples/search.yaml --explore --seed 0 > build/plateau.json
build/spinach verify examples/search.yaml build/plateau.json
```

## C++ and domain semantics

```cpp
using namespace spinach;
Amplitude a;
a.expression = decode_expression(encoded_tree, &a.nonzero);
for (auto leg : {"1", "2", "3", "4", "5"})
  a.context.assume_massless(leg);
a.context.assume_momentum_conservation({"1", "2", "3", "4", "5"});
SearchOptions limits;
limits.explore = true;
auto result = simplify_amplitude(a, limits);
bool valid = verify_derivation(a, result.expression, result.proof);
```

`encode_expression` emits a compact JSON operator tree valid as flow YAML. It sorts commutative children and normalizes the sign of composite factors. It preserves the bracket order so replay can record orientation explicitly. The core codec accepts interned `spa`, `spb`, `sij`, real rational `number` strings, `add`, `mul` and integer `pow` in the range −1024 through 1024. The CLI additionally translates `neg` and the mapping form of `pow`. The codec limits recursion to 128 levels and rational literals to 4,096 bytes. The expansion pass rejects a conservative distributive work estimate above 100,000 terms. Use trusted, bounded inputs. A candidate budget does not cap parsing, memory, individual GiNaC operations or callback time.

The expression tree alone omits kinematic assumptions and guards. Keep the original document for replay. In C++, supply any guards lost before the API sees an expression. For instance GiNaC turns `x/x` into 1 before the call, so include `x` in `a.nonzero`. The guard accumulator in `decode_expression` preserves those restrictions when parsing. Equivalence is conditional on all guards and the indicated kinematic declarations. The reducer rejects readily detectable zero denominators. In a conserved massless set of two or three legs, the two spinor row spaces are orthogonal. Their ranks sum to at most the number of legs. Demanding a nonzero angle minor and a nonzero square minor within the same set would require rank sum four. The reducer rejects that combination in explicit factors of guards and poles. It does not decide satisfiability of arbitrary constraints. Check a witness separately.

## Search and proof

1. Orient bracket and invariant leaves. Try exact polynomial division of composite poles and keep a cheaper quotient. Expand and collect terms, retaining composite denominators. Factor common powers at the end when this shortens the result.
2. Try Schouten on pairs with four distinct endpoints. For momentum conservation use the projected sum `sum_r <ir>[rj] = 0` only for an explicit, distinct all-outgoing set of massless legs with massless projection endpoints. Projection endpoints may be spectators. Independent sets stay separate. The search treats `sij` as a symmetric atom. Use the existing contextual simplifier for linear Mandelstam elimination.
3. Compare costs lexicographically by expanded term count, then expression tree size. Zero has no terms. The tree size includes powers, exponents and non-unit coefficients, ignoring multiplicative unit signs. The greedy mode retains only strict term drops. Exploration keeps up to 32 pending states, prioritizing the lowest cost by default. A seeded Mersenne Twister breaks ties. Growth is relative to the expanded count after preparation. Distinct states are tracked by exact GiNaC differences from the common root. A state discarded by the width limit stays visited.
4. Stop at zero or one term, an exhausted candidate or depth limit, a greedy stop, or an empty or pruned frontier. The best state is replayed before return. `MovePolicy` may assign a larger integer to moves to explore first. Its score never changes the result comparison or proof obligations.

For sums of at most 32 terms, the solver also compares direct Laurent exponents of two summands. If T has one more power of each selected bracket than U, removing those factors from T can expose only poles already present in U. No assumption that U itself is nonzero is needed. The checker inspects factors independently, reconstructs the oriented zero polynomial and subtracts its signed multiple. It checks the exact before/after strings, labels, conserved set, guards and endpoint. It shares the codec and elementary GiNaC normalization with the solver. It does not enumerate candidates or call a policy.

### Direct six-point reduction

Before enumerating local moves, the solver tries a fixed chart pass on expanded bracket sums with 33–2,048 terms, 2–16 distinct composite pole patterns, at most 24 pole bases and powers of magnitude at most 16. It requires six explicitly conserved massless legs, no outside symbols, and disjoint angle and square pivots already inverted in the sum. Other inputs keep the existing local rules. The pass uses at most 100,000 predicted channel products, at most 4,096 collected numerator terms before exact division and at most 512 after division. These work limits are separate from the local candidate budget. Use `--budget 0` to isolate preparation and final factoring. A zero local budget reports `candidate_limit` for a multi-term result.

The `chart` record gives the four ordered basis labels `[p,q,r,s]` and the full conserved set. The two pivot determinants remain symbolic. Conservation determines the dotted spinors at p and q. The reducer collects groups sharing composite denominators, combines the groups, divides out exact factors and matches polynomial terms to one or two brackets. The lift may increase powers of existing poles. Verification checks the canonical frame, rejects new poles and clears a single denominator for the entire difference. It requires an identically zero polynomial in all 14 variables. See the [six-gluon benchmark](https://github.com/lalmei/spinach/tree/main/benchmarks/search) for commands and measured limits.

## Massless phase space

`PhaseSpace` maps labels to independent angle and square spinors with outgoing momentum given by their outer product. The convention is `<ij> = det(angle_i,angle_j)`, `[ij] = det(square_j,square_i)`, and `sij = <ij>[ji]` in signature (+---). `massless_spinors(E,px,py,pz)` factors a nonzero null momentum, including crossed beams. Its pivot fixes a little-group scale. Match scales before comparing helicity amplitudes.

```cpp
PhaseSpace point{
  {"1", massless_spinors(-1, 0, 0, -1)},
  {"2", massless_spinors(-1, 0, 0,  1)},
  {"3", massless_spinors( 1, 1, 0,  0)},
  {"4", massless_spinors( 1,-1, 0,  0)}
};
if (!conserves_momentum(point)) throw std::runtime_error("momentum sum");
auto exact = evaluate_massless(spa("1","2") * spb("2","1"), point);
GiNaC::Digits = 80;
auto floating = approximate_phase_space(point);
auto check = evaluate_massless(sij("1","2"), floating);
```

For multiple conservation relations check the corresponding subsets individually. To evaluate a simplified expression on the original domain, decode each `result.proof.nonzero` string and pass the resulting vector as the third argument to `evaluate_massless`. Floating evaluation rejects exact poles. Choose precision and a near-pole tolerance for your physical scale. `GiNaC::Digits` is global, so set it before converting exact inputs and restore it as appropriate.
