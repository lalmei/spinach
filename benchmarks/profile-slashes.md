# Twelve-slash trace profile

The fixture is one symbolic-D fermion trace of twelve distinct off-shell momenta. All 10,395 pairings (11 × 9 × 7 × 5 × 3 × 1) give different scalar-product monomials. Collecting equal input words leaves this fixture with one trace to evaluate.

## Measured hot paths

On an Apple M3, macOS `sample` recorded three seconds of repeated release-build reductions at a requested one-millisecond interval. Both drivers suppress expression printing. The C++ driver verifies the term count each iteration. The native sample used the same single-word kernel as the collection benchmark. Profiles estimate the share of each engine's time and exclude the benchmark's command-line parsing and startup measurements.

| Engine and denominator | Call path | Samples | Share |
| --- | --- | ---: | ---: |
| Spinach, 2,374 inside `reduce_dirac_trace` | Final GiNaC `add::expand` | 1,490 | 62.8% |
| | Building the factored sum in the recursive reducer | 855 | 36.0% |
| | Other | 29 | 1.2% |
| FORM 5.0.2, 2,339 inside `DoExecute` | `TraceN`, including term generation and normalization | 1,790 | 76.5% |
| | `EndSort` | 541 | 23.1% |
| | Other | 8 | 0.3% |

Spinach builds nested GiNaC sums during the pairing recursion. The largest sampled operation then distributes products over those sums to construct the expanded result. The expansion stacks include factor comparison, flattening nested expressions, allocation and release. FORM generates and normalizes terms during `TraceN` and sorts the result at the module boundary. The profiles suggest measuring a reducer that emits signed monomials directly into a flat collection. The sampled percentages describe the current execution and cannot predict the speedup of that change.

## Reproduce on macOS

From the repository root, with a release library in `build-dirac` and serial FORM on `PATH`, run these commands one profile at a time.

```sh
c++ -std=c++17 -O3 -g benchmarks/profile_slashes.cpp -Iinclude \
    -Lbuild-dirac -Wl,-rpath,"$PWD/build-dirac" -lspinach \
    $(pkg-config --libs --cflags ginac) -o /tmp/profile_slashes
/tmp/profile_slashes 160 &
pid=$!
sample "$pid" 3 1 -file /tmp/spinach-slashes.sample
wait "$pid"

form -q benchmarks/profile_slashes.frm &
pid=$!
sleep 0.4
sample "$pid" 3 1 -file /tmp/form-slashes.sample
wait "$pid"
```

The FORM loop drops the expanded result between iterations. Each iteration computes a new trace. For wall-clock comparisons, use the matched driver in `dirac_bench.py`, which also verifies exact symbolic equality.
