# Internal Design

This page describes implementation details that are useful for contributors. They are not part of the public API.

## GiNaC expressions as the substrate

Spinach returns `GiNaC::ex` from every public constructor. This keeps the library compatible with normal GiNaC workflows:

- arithmetic with `+`, `-`, `*`, `/`, and `pow`
- expansion and collection
- symbolic substitution
- expression traversal
- existing GiNaC output streams

The tradeoff is that Spinach must encode domain-specific objects in a way that can be recognized later.

## Interned symbols

The current implementation represents spinor objects as interned GiNaC symbols with names such as:

```text
__spinach_spa(1,2)
__spinach_spb(1,2)
__spinach_sij(1,2)
__spinach_chain(1>2@S:P,)
__spinach_mspa(p:I,q:J)
__spinach_epsv(p:mu,I:J)
__spinach_dot(mom:p,epsv:p:mu:I:J)
__spinach_metric(mu,nu)
```

When the first payload contains a comma, the kind carries its byte length. For example, `__spinach_spa#3(a,b,c)` represents labels `a,b` and `c`, while `__spinach_spa(a,b,c)` represents `a` and `b,c`.

Chains encode structured segments in the `first` payload field:

```text
left>right@S:P;G:mu
```

Segment codes are `S:label` for slash insertions and `G:index` for gamma insertions. Legacy pipe payloads such as `1|P|2` still parse for backward compatibility.

Interning matters because two GiNaC symbols with the same printed name are not necessarily the same symbolic object. `make_spinor_symbol` keeps a registry so repeated calls like `spa("1", "2")` return expressions backed by the same symbol object.

## Parsing Spinach symbols

The simplifier calls `parse_spinor_symbol` to recognize Spinach-owned symbols and recover:

- the object kind
- the first label
- the second label

For chains, `parse_spinor_chain` decodes the structured payload into endpoints and segments. Massive objects have their own typed parser helpers such as `parse_massive_spinor_bracket`, `parse_lg_eps`, and `parse_massive_vector`. Tensor objects use typed helpers such as `parse_dot`, `parse_lorentz_operand`, and `parse_metric`.

Metric-vector contraction is implemented as a product-level pass over parsed tensor factors. The pass rewrites only unique contractions between a non-diagonal `metric(mu, nu)` factor and a supported explicit vector operand such as `epsv(..., nu)`. It does not infer contractions from printed names and does not contract metric chains, vector-vector products, or traces.

Expressions that are not Spinach symbols are left alone.

## Kinematic contexts

`KinematicContext` is plain public state for assumptions that should not be global rewrite rules. The context-aware `simplify_spinor(expr, context)` overload lives outside the default simplifier path: it runs the default simplifier, applies explicit context assumptions, and then runs the default simplifier again for ordinary GiNaC cleanup.

`src/kinematics.cpp` reduces diagonal `dot(p,p)` terms according to the declared mass shell. For each all-outgoing set of explicitly massless labels, it contracts the declared sum with every explicitly massless momentum in the context, collects the resulting linear equations, and solves the eligible sets together with `GiNaC::lsolve`. Sorting the pair variables lexicographically gives a common basis across calls. Substitution works on both sides of a rational expression.

## Simplifier shape

The simplifier has three layers:

- leaf simplification for one Spinach symbol
- recursive rebuilding for GiNaC containers
- sum-level reduction for angle and square Schouten identities

Leaf simplification handles local bracket, invariant, chain, massive-object, and tensor-object canonicalization rules. Chain simplification runs through `canonicalize_spinor_chain` before bracket rules on other symbol kinds. Recursive rebuilding walks supported GiNaC expression types, simplifies operands, and rebuilds the expression so GiNaC can perform ordinary algebraic cleanup. Sum-level Schouten reduction follows rebuilding. If the angle pass leaves a single term, its factors stay together. Momentum-conservation substitutions run in the context-aware overload.

## Chain representation

Chains use interned symbols with structured payloads rather than opaque pipe strings. The simplifier canonicalizes endpoints on empty chains and preserves the order of inserted chains. The explicit massless chain expansion walks the labels in order and alternates bracket types. For an even slash trace, the same construction closes the cycle at its first label and sums both chiralities.

## Closed Dirac traces

Before tracing a weighted sum, the reducer hashes each complete gamma word and adds the exact coefficients of matching words. The hash includes generator order, kind, and label. A bucket match still requires equality at every position.

The pairing recursion carries a sign and a key representing the product of commuting factors. Each trace uses a contiguous buffer of gamma nodes. A branch temporarily unlinks the selected pair, applies any dummy-index substitution, and restores both before visiting the next partner. The factor table holds one GiNaC expression per distinct atom. For a sum of traces, one 64-bit word holds two-bit occurrence counts for the first 32 interned tensor factors. Entering and leaving a branch increments and decrements the appropriate count. Higher IDs and occurrences beyond three go into a sorted overflow vector. The packed word and overflow vector together form the exact monomial key. For a single word with distinct generators and a numeric coefficient, each pairing yields a unique product when the frame supplies no extra identities. The reducer stores these equal-length records contiguously. For products of five or more plain symbol factors on this path, it splits each record before the last three IDs. The next 15 matchings of the six remaining generators share a prefix product. A local table holds up to 2,048 suffix products keyed by the exact three IDs. GiNaC merges the two canonical partial products to construct the final monomial. Before constructing the sum on this path, the reducer orders term positions by the GiNaC hash of each product in four byte-wise radix passes. The public GiNaC sum constructor resolves equal hashes by comparing expressions and performs the final collection.

Before enumerating partners, the reducer checks for equal adjacent generators and for a repeated Lorentz index enclosing one generator. Cyclicity extends both checks across the ends of the trace. A contracted sandwich contributes the exact factor `2-D`. When two generators remain, the reducer appends their signed product directly.

During recursion, a pair of generator IDs maps to an interned tensor factor. For IDs below 32, each trace context grows a table by rows as it encounters generators and fills symmetric entries on the first lookup. The full table uses 4 KiB. A pair containing a higher ID goes into a sparse hash table on demand. The dimension and HV frame are fixed for the cache’s lifetime, and the context also caches the factor for a contracted γμ X γ^μ sandwich with one intervening generator.

During word accumulation, separate label tables assign generator IDs to slashes and Lorentz indices. For one- and two-byte names, each kind has a 64-slot lookup table. A hit compares both bytes and the length. A miss or longer name goes through the canonical label map, so collisions preserve generator identity. The reducer validates each new label and reuses an index-count buffer, clearing the indices touched by the previous word. For multiword sums, a bounded cache maps an exact scalar weight to its interned symbolic factor and signed numeric contributions. The hash table uses GiNaC expression equality to distinguish colliding weights. A miss after 128 stored weights starts a fresh cache. The word’s gamma-five sign selects the contribution to use. Integer sums use checked machine arithmetic while they fit in a signed long. An overflow, rational contribution, or larger integer promotes that monomial’s accumulator to GiNaC for exact addition.

After tracing, the reducer constructs the public GiNaC sum from the surviving products. For composite dimensions and weights, it expands each distinct product of composite factors once. When the expansion consists of numeric coefficients and symbol powers with small positive integer exponents, the reducer merges those powers with the tensor factors and collects equal monomials before constructing the GiNaC sum. Factor IDs stay stable through expansion, so a bit mask can separate ordinary symbols from composite factors in the packed key. The converter reads each distinct factor with its multiplicity directly from the key when constructing GiNaC products. It reuses one buffer of factor/exponent pairs across products. GiNaC sorts and combines each product’s factors. When at least two factors remain and every input base is a plain GiNaC symbol, the reducer marks the product evaluated with `hold()`. All exponents on this path are positive integers. A single remaining base or a symbol subclass goes through GiNaC’s evaluator. Small coefficients stay in machine integers during recollection, with exact arithmetic for larger products and sums. Other expressions use GiNaC’s general expansion. The [Dirac trace reference](dirac.md) gives the dimension and gamma-five conventions.

## Why not custom GiNaC classes yet?

Custom GiNaC classes may become useful once Spinach needs richer printing, structured spinor chains, or metadata-carrying expressions. The first implementation avoids that complexity because the immediate goal is a stable build, a small public API, and regression-tested local simplification.

Moving to custom classes should be justified by a concrete need, such as:

- representing chain endpoints and insertions structurally
- attaching assumptions or kinematic contexts

LaTeX-like display formatting already lives in `format_latex`; custom GiNaC classes would still help if chains or assumptions need structured metadata beyond interned symbols.

## Contributor guidelines

When adding algebra rules:

- keep local, assumption-free rules separate from context-dependent rules
- add focused tests before broad examples
- prefer deterministic canonical forms
- document sign conventions next to the tests
- avoid changing internal symbol names unless migration is deliberate
