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
