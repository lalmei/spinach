# Twelve-slash trace profile

The fixture is one symbolic-D fermion trace of twelve distinct off-shell momenta. All 10,395 pairings (11 × 9 × 7 × 5 × 3 × 1) give different scalar-product monomials. Collecting equal input words leaves this fixture with one trace to evaluate.

## Before direct monomial emission

On an Apple M3, macOS `sample` recorded three seconds of repeated release-build reductions at a requested one-millisecond interval. Both drivers suppress expression printing. The C++ driver verifies the term count each iteration. The native sample used the single-word kernel from the collection benchmark. Profiles estimate the share of each engine's time and exclude the benchmark's command-line parsing and startup measurements.

| Engine and denominator | Call path | Samples | Share |
| --- | --- | ---: | ---: |
| Spinach, 2,374 inside `reduce_dirac_trace` | Final GiNaC `add::expand` | 1,490 | 62.8% |
| | Building the factored sum in the recursive reducer | 855 | 36.0% |
| | Other | 29 | 1.2% |
| FORM 5.0.2, 2,339 inside `DoExecute` | `TraceN`, including term generation and normalization | 1,790 | 76.5% |
| | `EndSort` | 541 | 23.1% |
| | Other | 8 | 0.3% |

The original reducer built nested GiNaC sums during the pairing recursion. The largest sampled operation then distributes products over those sums to construct the expanded result. The expansion stacks include factor comparison, flattening nested expressions, allocation and release. FORM generates and normalizes terms during `TraceN` and sorts the result at the module boundary.

## Direct monomial emission

The repeat on the same M3 and FORM 5.0.2 used the same fixture, profiler, interval, and three-second sampling window. The C++ process ran 500 reductions to keep it active through sampling.

| Engine and denominator | Call path | Samples | Share |
| --- | --- | ---: | ---: |
| Spinach, 2,130 inside `reduce_dirac_trace` | Recursive pairing and emission of signed products | 1,295 | 60.8% |
| | Constructing the GiNaC sum from all products | 654 | 30.7% |
| | Final expansion | 113 | 5.3% |
| | Other | 68 | 3.2% |
| FORM, 2,199 inside `DoExecute` | `TraceN`, including normalization | 1,667 | 75.8% |
| | `EndSort` | 521 | 23.7% |
| | Other | 11 | 0.5% |

Final expansion fell from 62.8% to 5.3% of samples inside the reducer. Product creation and assembly of the final sum now account for most of that scope. Of the 1,295 emission samples, 490 entered GiNaC through its vector-of-factors `mul` constructor and 459 through `ex::construct_from_basic`. The sampled call paths measure shares within each build. Use the matched wall times to quantify the absolute gap to FORM.

## Compact native monomials

The next release-build sample used 650 reductions of the same trace and the same three-second window. All 10,395 monomials survive. GiNaC must materialize every product for the expanded public result.

| Engine and denominator | Call path | Samples | Share |
| --- | --- | ---: | ---: |
| Spinach, 2,261 inside `reduce_dirac_trace` | `Trace::finish`, materializing the expanded GiNaC result | 1,900 | 84.0% |
| | `Trace::accumulate`, pairing and accumulating native monomials | 355 | 15.7% |
| | Other | 6 | 0.3% |
| FORM, 2,237 inside `DoExecute` | `TraceN`, including normalization | 1,711 | 76.5% |
| | `EndSort` | 516 | 23.1% |
| | Other | 10 | 0.4% |

Within the 1,900 materialization samples, 720 entered GiNaC through the product constructor, 542 through `ex::construct_from_basic`, and 491 through the sum constructor. These disjoint entry paths accounted for 92.3% of the sampled materialization time. The previous implementation built each GiNaC product during emission. The new implementation performs that work at the output boundary, which now dominates this trace. The elapsed-time comparison in the [benchmark results](README.md) measures the overall effect.

## Reproduce on macOS

From the repository root, with a release library in `build-dirac` and serial FORM on `PATH`, run these commands one profile at a time.

```sh
c++ -std=c++17 -O3 -g benchmarks/profile_slashes.cpp -Iinclude \
    -Lbuild-dirac -Wl,-rpath,"$PWD/build-dirac" -lspinach \
    $(pkg-config --libs --cflags ginac) -o /tmp/profile_slashes
/tmp/profile_slashes 650 &
pid=$!
sleep 0.12
sample "$pid" 3 1 -file /tmp/spinach-slashes.sample
wait "$pid"

form -q benchmarks/profile_slashes.frm &
pid=$!
sleep 0.4
sample "$pid" 3 1 -file /tmp/form-slashes.sample
wait "$pid"
```

The FORM loop drops the expanded result between iterations. Each iteration computes a new trace. For wall-clock comparisons, use the matched driver in `dirac_bench.py`, which also verifies exact symbolic equality.

## Reusing partial products in a single trace

Both engines expanded the symbolic-D trace of 12 distinct slashes into 10,395 monomials. On Apple M3, macOS sampled each engine separately at a requested 1 ms interval while it repeated the trace. The Spinach baseline was the release library at `7975882`, with the same single-word input as the benchmark. The FORM profile repeated the trace with serial FORM 5.0.2.

| Engine and scope | Sampled call path | Samples | Share of scope |
| --- | --- | ---: | ---: |
| Spinach, 1,784 reducer stacks | Materialize the expression in `MonomialSum::finish` | 1,647 | 92.3% |
| | Accumulate the trace | 126 | 7.1% |
| FORM, 2,407 `DoExecute` stacks | `TraceN` including normalization | 1,840 | 76.4% |
| | `EndSort` | 548 | 22.8% |

At the main GiNaC product constructor call site, the profiler recorded 843 stacks. Of those, 494 were flattening factors, 247 were sorting, and 96 were combining equal factors. At the main sum constructor site, 448 of 617 stacks were sorting. Releasing returned GiNaC nodes at the end of the batch driver accounted for at least 254 of 2,109 main-thread samples, outside the reducer. These counts locate costs within each engine. Whole-process timing measures the absolute gap between them.

Spinach now constructs partial products once and uses GiNaC’s binary product constructor to merge their sorted factors. For six factors per monomial, consecutive matchings share the first three factors. A bounded cache reuses products of the last three factors. This path is eligible for a single distinct-generator trace with at least five factors per product and plain symbol bases.

| Workload | Build | Product loop (ms) | Final sum (ms) | All finalization (ms) | Trace accumulation (ms) |
| --- | --- | ---: | ---: | ---: | ---: |
| Single 12-slash trace | Before | 2.462 | 1.495 | 3.973 | 0.276 |
| Single 12-slash trace | After | 1.166 | 1.464 | 2.643 | 0.271 |
| 8,192 terms, symbolic D | Before | 0.968 | 0.611 | 1.879 | 1.175 |
| 8,192 terms, symbolic D | After | 0.994 | 0.616 | 1.914 | 1.255 |

These are thread CPU medians across 80 warm reductions per build and fixture. Four processes per build each executed 21 reductions, dropping the first. Total finalization includes cleanup and native polynomial recollection where applicable. Eighty observations per build returned 10,395 terms on the single trace and 4,448 on the batch. Product construction fell by 52.6% for the single trace. The final sum became its most expensive phase, taking 1.464 ms. In the candidate stack sample, 927 of 2,290 main-thread stacks were inside sum constructors and 555 inside product constructors. [Phase measurements](dirac-single-trace-phases-m3.csv) · [Whole-process CPU and memory](single-trace-resources.md)

## Ordering the final GiNaC sum

The reference library at `204053d` builds 10,395 products for the single 12-slash trace. In its recorded macOS stack sample, 917 stacks entered the main bulk GiNaC sum constructor. Sorting the terms accounted for 652 of these (71.1%), flattening the inputs for 226 (24.6%), and combining matching terms for 39 (4.3%). These counts are conditional on that constructor call. The end-to-end measurements include product construction, startup and teardown as well.

On the single distinct-generator path that reuses partial products, Spinach now records each term’s GiNaC product hash and original position. Four stable byte-wise passes order the positions by hash before gathering the terms. GiNaC’s public sum constructor still compares the expressions, resolves hash collisions, and collects coefficients. The temporary ordering buffers are released before GiNaC constructs the sum.

| Workload | Phase, median thread CPU | Before (ms) | After (ms) |
| --- | --- | ---: | ---: |
| Single 12-slash trace | Construct 10,395 products | 1.175 | 1.183 |
| | Build final sum, including preordering | 1.496 | 0.714 |
| | All finalization | 2.683 | 1.920 |
| 8,192 terms, symbolic D | Construct 4,448 products | 0.996 | 0.967 |
| | Build final sum | 0.610 | 0.611 |
| | All finalization | 1.929 | 1.872 |

Each phase used 80 warm observations per build and fixture, with four processes per build and one discarded warmup per process. On the single trace the sum timer starts immediately after the products have been built. It includes hash extraction, all radix passes, term gathering, release of temporary ordering storage, and GiNaC sum construction and evaluation. The measured saving was 0.782 ms (52.3%). Product construction is now the larger phase.

Of the candidate’s 346 stacks in the main bulk sum constructor, 39 samples (11.3%) were sorting, 275 were flattening, and 32 were combining. Work done before the constructor appears in the phase timer. [Raw phase measurements](dirac-final-sum-phases-m3.csv) · [CPU and memory comparisons](final-sum-resources.md)
