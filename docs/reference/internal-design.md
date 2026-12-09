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

In `src/dirac.cpp`, `reduce_dirac_sum` groups ordered words, `Trace` generates their signed pairings, and `MonomialSum` collects the contributions and builds the returned `GiNaC::ex`. One call shares a dimension and a gamma-five prescription. [Trace conventions and public API](dirac.md)

### Group and prepare the words

The group key is the entire ordered sequence of generator kinds and labels. A hash match triggers an element-by-element equality check. Spinach adds each group's coefficients in GiNaC and expands the resulting weight once. Even a word with zero net weight passes through validation.

For the anticommuting prescription, two γ₅ insertions contribute a minus sign for each ordinary generator between them. In the HV prescription the reducer drops adjacent γ₅ pairs and expands each remaining γ₅ into four physical frame slashes with a factor of *i*. The resulting words feed the same pairing code.

Slashes and Lorentz indices have separate label maps. Each kind also has a 64-slot table for one- and two-byte labels, with the complete bytes and length checked on each hit. Generator IDs persist across the batch. Each new word clears only the index counts touched by its predecessor. A multiword trace context caches up to 128 distinct prepared weights, including their symbolic factors and signed numeric contributions.

### Generate signed pairings

For an even word, pair its first generator with each remaining generator in order. Removing the pair leaves a shorter trace. The first partner contributes with a plus sign and each subsequent partner reverses the sign. For four slashed momenta the three branches give

```text
tr(slash(a) slash(b) slash(c) slash(d))
  = 4 [(a·b)(c·d) − (a·c)(b·d) + (a·d)(b·c)].
```

A pair can also yield a metric, an indexed momentum, or the dimension. If a paired index has a second occurrence in the remaining word, the recursion substitutes the partner into that occurrence. The nodes occupy one contiguous buffer. Each branch restores its links, substituted ID and accumulated factors before visiting the next partner.

Equal adjacent generators and a contracted sandwich with one intervening generator simplify before branching. Cyclicity allows either pattern to cross the trace boundary. The sandwich supplies the factor `2-D`, and the final two generators contribute their signed factor directly. Pair factors are interned for the lifetime of the trace context. Generator IDs below 32 use a symmetric direct lookup table of at most 4 KiB. Pairs with larger IDs use a sparse table.

### Collect the mixed batch

Different words and pairings can produce the same commuting product. `ProductKey` packs the first 32 factor multiplicities into a 64-bit word, two bits per factor. A sorted vector stores higher factor IDs and copies beyond the third. Both parts participate in equality. `CoefficientSum` uses checked signed-long addition and promotes to GiNaC arithmetic for overflow, larger integers or rational contributions.

For a composite dimension such as `2-2*eps`, or a composite scalar weight, the converter expands each distinct product of composite factors once on the polynomial path. Stable factor IDs let it separate ordinary symbols with a bit mask, merge symbol powers into the native keys and collect the resulting terms. Expressions outside the supported polynomial form use GiNaC’s general expansion.

The converter reads factor powers from the surviving keys into a reusable buffer. GiNaC sorts and combines each product. When at least two factors remain and the inputs are plain symbols with positive integer exponents, `hold()` records that the product is already evaluated. A single remaining base or a symbol subclass goes through GiNaC’s evaluator.

### Materialize a single distinct-generator trace

For one word with distinct generators, a numeric weight and no HV frame, every perfect matching yields a distinct monomial. Twelve distinct slashes produce 11 × 9 × 7 × 5 × 3 × 1 = 10,395 products, each with six factors. Spinach appends the fixed-width factor-ID records contiguously.

For products with at least five plain symbol factors, `append_split_products` splits off the final three IDs. The 15 matchings of the remaining six generators share a prefix product. A local table caches up to 2,048 suffix products by their exact three IDs. GiNaC’s binary product constructor merges the two canonical pieces.

Finally, four byte-wise radix passes order the term positions by their GiNaC product hashes. The temporary ordering buffers are released before GiNaC’s public sum constructor compares expressions, resolves hash ties and performs the final collection. Inputs that exceed the 32-bit position range go directly to the same constructor.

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
