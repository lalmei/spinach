# Closed fermion traces against FORM

From the Spinach repository root, build a release library and run the matched single-process workloads on macOS or Linux. The runner needs Python 3, a C++17 compiler, pkg-config, GiNaC, and a serial FORM executable. Pass an absolute path with `--form` when FORM is outside `PATH`.

```sh
meson setup --buildtype release build-dirac
meson compile -C build-dirac
python3 benchmarks/dirac_bench.py --build build-dirac --batch 8192 --samples 5
```

Both engines receive the same ordered gamma words, mass powers, and signed coefficients. Each timed invocation processes an entire case. The runner measures wall time from starting the executable through exit, including input parsing, trace reduction, and collection of the exact sum. It compiles the C++ driver once and checks symbolic equality before timing. Timed processes suppress result printing. The CSV gives the median wall time of five runs after one warmup, rotating engine order, and the largest peak resident memory across those runs. FORM can collect repeated input words during its initial sort. Spinach collects the coefficients of identical ordered words for each gamma-five prescription before tracing.

## Workloads

- The contracted check evaluates `tr(γμ slash(p) γ^μ slash(q))` in symbolic D and at D = 2 − 2ε.
- Distinct-slash traces range from four to twelve off-shell momenta. Twelve slashes generate 10,395 distinct scalar-product monomials.
- The massive polarization numerator uses γμ (slash(l) + m) γν (slash(l + q) + m), retaining both free indices. Each axial vertex inserts γ5 after the gamma matrix. Both axial vertices use the same prescription, either paired anticommuting γ5 or HV.
- The odd-HV cases use γ5 = i slash(e0) slash(e1) slash(e2) slash(e3) with an ordered orthonormal (+−−−) frame. They exercise orientation, a D-dimensional index contraction across four frame slashes, and four generic off-shell slash insertions.
- The seeded mixed batch draws slash labels from six off-shell momenta and combines integer weights, mass powers, adjacent and separated contractions with up to two dummy indices, and paired anticommuting γ5 in half its words. The batch is synthetic. Its input is a sum of numerator terms after rule insertion.

For each case the runner translates Spinach's reduced tensor atoms to FORM syntax and requires the exact expanded difference against FORM's own `TraceN` result to vanish. For paired anticommuting γ5, FORM reduces the paired built-in insertions. For HV, FORM traces the expanded frame definition and applies orthonormality. The `eps` rows specialize the Lorentz dimension to 2 − 2ε with tr(1) = 4. In the C++ process ε is supplied in the dimension argument. FORM substitutes it after `TraceN`. Physical HV benchmarks use symbolic D.

## CPU and memory overview after reusing partial products

Apple M3, GiNaC 1.8.10, serial FORM 5.0.2. Each value is the median of 36 fresh processes for that engine and workload. CPU includes startup, input parsing, algebra, and teardown. RSS is each process’s peak resident memory. The baseline at `7975882` was rerun alongside the new build.

| Workload | Spinach CPU before → after (ms) | FORM CPU (ms) | Spinach RSS before → after (MiB) | FORM RSS (MiB) |
| --- | ---: | ---: | ---: | ---: |
| Single 12-slash trace, symbolic D | 9.02 → 7.76 | 6.45 | 6.78 → 7.05 | 5.59 |
| 8,192 terms, symbolic D | 14.58 → 14.63 | 26.63 | 9.69 → 9.70 | 10.44 |
| 8,192 terms, D = 2−2ε | 13.43 → 13.48 | 32.25 | 9.23 → 9.25 | 12.62 |

Reusing partial products cut the single-trace product loop from 2.462 to 1.166 ms of thread CPU. The gap between the whole-process CPU medians for Spinach and FORM narrowed from 2.57 to 1.31 ms. Peak memory rose by a median paired 0.27 MiB. Neither batch showed a clear whole-process CPU change. Both complete benchmark runs passed all 15 exact FORM checks. [Single-trace profiles](profile-slashes.md#reusing-partial-products-in-a-single-trace) · [Full resource tables and paired differences](single-trace-resources.md) · [Previous GiNaC conversion benchmark](product-sum-resources.md)

## Recorded run

[Original benchmark output (before collection)](dirac-form-m3.csv) records Apple M3 arm64, Apple clang 21.0.0, optimization level 3, GiNaC 1.8.10 and serial FORM 5.0.2. Small single-numerator timings include process startup. The twelve-slash and 8,192-word cases exercise large expressions and batch throughput, respectively.

The [collection benchmark](dirac-form-collected-m3.csv) includes an interleaved run of the original executable from commit `c53dfc8` as `Spinach-before`. To reproduce this control, compile the benchmark driver against the release library from that revision, keep that library on its runtime search path, and pass the executable to the new driver with `--baseline-runner /absolute/path/to/runner`.

The 8,192 input rows contain 4,943 distinct ordered words. Exact cancellation removes another 82, giving 4,861 trace evaluations. The two-slash subset falls from 2,731 input rows to 104 surviving words, while the six-slash subset falls from 2,730 to 2,709. These lengths count momentum slashes before inserting contracted indices and gamma-five factors. In symbolic D, median wall time fell from 519.16 to 476.42 ms and peak RSS increased from 18.6 to 20.0 MiB. FORM took 28.21 ms. At D = 2−2ε the medians were 567.81 ms before collection, 488.42 ms after, and 35.17 ms for FORM.

The [twelve-slash profiles](profile-slashes.md) break down the single-word case using sampled stacks from both engines.

## Direct emission of signed monomials

The [flat-emission run](dirac-form-flat-m3.csv) uses the same fixtures and methodology, with the collection implementation from `d306ca4` as the interleaved `Spinach-before` executable. All 15 expanded symbolic differences against FORM were zero.

| Workload | Collected words, ms | Direct emission, ms | FORM, ms |
| --- | ---: | ---: | ---: |
| 12 distinct slashes | 53.87 | 15.71 | 8.03 |
| 8,192 words, symbolic D | 472.69 | 284.58 | 29.25 |
| 8,192 words, D = 2−2ε | 488.78 | 343.47 | 34.81 |

On the twelve-slash case, direct emission removed 38.16 ms from the previous 45.84 ms difference against FORM (83.2%). The peak resident footprint fell from 9.8 to 8.0 MiB. The [sampling profiles](profile-slashes.md) show how the time distribution changed inside each engine.

## Native monomial collection

The [native monomial run](dirac-form-native-m3.csv) compares this implementation against the direct-emission executable from `3c64923` and serial FORM 5.0.2. Each of the 15 native results had a zero symbolic difference against FORM.

| Workload | Direct emission, ms | Native collection, ms | FORM, ms | Previous gap closed |
| --- | ---: | ---: | ---: | ---: |
| 12 distinct slashes | 14.80 | 11.83 | 7.43 | 40.3% |
| 8,192 words, symbolic D | 284.80 | 93.61 | 28.61 | 74.6% |
| 8,192 words, D = 2−2ε | 338.37 | 95.21 | 33.20 | 79.7% |

The gap closed is the Spinach time saved divided by the previous Spinach time minus the FORM time in the same run. See the [twelve-slash profile](profile-slashes.md) and [symbolic-D batch profile](profile-batch.md) for the before-and-after sampling results.

## Exact coefficient accumulation

The [coefficient benchmark](dirac-form-coefficients-m3.csv) uses the compact monomial reducer from `b4c3b05` as its interleaved control. All 15 updated results matched FORM exactly. Five-run median process times on Apple M3 were:

| 8,192-term batch | Previous Spinach, ms | Checked integer accumulation, ms | FORM, ms | Previous gap closed |
| --- | ---: | ---: | ---: | ---: |
| Symbolic D | 90.78 | 71.33 | 27.51 | 30.7% |
| D = 2−2ε | 99.04 | 79.72 | 33.97 | 29.7% |

The batch uses signed integer multipliers. Large and fractional coefficients exercise the exact fallback in the regression suite. The [repeated batch profile](profile-batch.md) compares identical inputs before and after this change.

## Reusing the pairing workspace

The [storage-reuse results](dirac-form-storage-m3.csv) contain two interleaved comparisons against the `a02f518` executable and serial FORM. All 15 fixtures matched symbolically in both runs. Other processes were using the M3 during measurement, and both controls took longer than in the earlier coefficient benchmark. Each row below compares five-run median wall times within the same run.

| 8,192-term batch | Run | Previous Spinach, ms | Reused storage, ms | FORM, ms | Previous gap closed |
| --- | --- | ---: | ---: | ---: | ---: |
| Symbolic D | First | 126.69 | 84.10 | 44.89 | 52.1% |
| Symbolic D | Repeat | 137.91 | 108.31 | 62.51 | 39.3% |
| D = 2−2ε | First | 123.05 | 91.92 | 56.76 | 47.0% |
| D = 2−2ε | Repeat | 128.00 | 100.67 | 56.40 | 38.2% |

The repeat also records median child CPU time (user plus system) in the CSV. It fell from 114.18 to 83.84 ms in symbolic D and from 120.02 to 92.73 ms at D = 2−2ε. The [batch profile and allocation probe](profile-batch.md) measure the change in allocation traffic separately from the timed runs.

## Pair-factor lookup

The [pair lookup results](dirac-form-pair-lookup-m3.csv) compare the indexed cache and the cached sandwich contraction factor with the previous `e315bad` executable and serial FORM. Both runs checked exact symbolic agreement for all 15 fixtures. Each reported time is the median of five interleaved measurements on a shared M3. Gap closure uses the previous Spinach and FORM times from that same run.

| Batch dimension | Run | Previous Spinach, ms | New Spinach, ms | FORM, ms | Wall-time gap closed |
| --- | --- | ---: | ---: | ---: | ---: |
| Symbolic D | First | 74.49 | 64.43 | 43.94 | 32.9% |
| Symbolic D | Repeat | 84.29 | 75.53 | 46.51 | 23.2% |
| D = 2−2ε | First | 84.16 | 72.99 | 51.92 | 34.6% |
| D = 2−2ε | Repeat | 139.24 | 98.94 | 68.78 | 57.2% |

The [batch profile](profile-batch.md) records the lookup call counts and sampled cost. The mixed batch uses eight generator labels and exercises the direct table. A separate regression covers larger ID sets and reversed pairs in the sparse fallback.

## Product-buffer insertion

The packed-count reducer and the preceding `cda27dd` build ran the same fixtures against serial FORM 5.0.2. Both runs gave a zero symbolic difference on every fixture. The table gives wall-clock medians from five interleaved measurements. Gap closure is the elapsed time saved relative to the original difference between Spinach and FORM within that run.

| Run | Dimension | Previous Spinach, ms | New Spinach, ms | FORM, ms | Previous gap closed |
| --- | --- | ---: | ---: | ---: | ---: |
| First | D | 45.26 | 40.35 | 30.43 | 33.1% |
| First | 2−2ε | 49.46 | 42.54 | 34.11 | 45.1% |
| Repeat | D | 43.62 | 37.38 | 27.79 | 39.4% |
| Repeat | 2−2ε | 48.83 | 43.07 | 33.85 | 38.5% |

The [CPU and peak-memory tables](product-buffer-resources.md) cover all 15 fixtures in both runs. The [batch profile](profile-batch.md) compares recursion and final conversion costs. The mixed batch fits in the packed representation. Tests exercise larger multiplicities and higher factor IDs through the overflow vector.

## Final conversion to GiNaC

The reducer caches expanded products of composite scalar factors and collects equal monomials before constructing the final GiNaC sum. The table compares commit `602a3e3`, the new converter, and serial FORM 5.0.2 on the 8,192-term fixture. Times are median wall milliseconds over five interleaved measurements per engine on Apple M3. All 15 fixtures passed the exact FORM comparison in each suite.

| Run | Dimension | Previous Spinach, ms | New Spinach, ms | FORM, ms | Previous gap closed |
| --- | --- | ---: | ---: | ---: | ---: |
| First | D | 43.53 | 38.76 | 30.89 | 37.7% |
| First | 2−2ε | 48.61 | 36.57 | 36.72 | 101.3% |
| Repeat | D | 38.86 | 34.67 | 29.12 | 43.0% |
| Repeat | 2−2ε | 45.54 | 34.22 | 35.01 | 107.5% |

With symbolic D, conversion closed 38–43% of the previous wall-time gap. At D = 2−2ε the new medians were within 0.8 ms of FORM. Gap closure is (previous Spinach − new Spinach) / (previous Spinach − FORM) for each run. The [CPU and peak-memory tables](ginac-conversion-resources.md) and [timing CSV](dirac-form-finalize-m3.csv) cover every fixture. The [batch profile](profile-batch.md) measures the cost of final conversion separately.

## Recursive pairing in the mixed batch

The new reducer contracts equal generators and one-generator dummy-index sandwiches across the trace boundary and emits the final pair directly. Both suites compared Spinach with the previous converter (`e296007`) and serial FORM 5.0.2 on an Apple M3. All 15 exact symbolic differences vanished. Wall times below are process medians over five interleaved measurements after a warmup.

| Run | Dimension | Previous Spinach, ms | New Spinach, ms | FORM, ms | Previous gap closed |
| --- | --- | ---: | ---: | ---: | ---: |
| First | D | 59.88 | 46.83 | 49.05 | 120.5% |
| First | 2−2ε | 69.56 | 46.68 | 64.46 | 448.6% |
| Repeat | D | 62.97 | 49.80 | 52.10 | 121.2% |
| Repeat | 2−2ε | 60.90 | 47.30 | 58.95 | 697.4% |

The symbolic-D batch saved about 13 ms in both runs. Its new wall medians were 2.2–2.3 ms below FORM on the shared host. At D = 2−2ε the original gap was only 1.95–5.10 ms, so the absolute timings are more informative than the percentage. Gap closure uses the old Spinach–FORM difference from the same run. The [CPU and peak-memory tables](recursive-pairing-resources.md), [raw timing CSV](dirac-form-recursion-m3.csv), and [batch profile](profile-batch.md) give the resource and phase breakdowns.

## Direct conversion of packed monomials to GiNaC

Spinach retained factor IDs during polynomial expansion and read multiplicities directly from the packed key. The following end-to-end wall times compare the previous release build (`34adfd0`), the new converter, and serial FORM 5.0.2 on Apple M3. Each entry is the median of five interleaved measurements after a warmup. Each run passed all 15 exact symbolic comparisons with FORM.

| Run | Dimension | Previous Spinach, ms | New Spinach, ms | FORM, ms | Spinach time saved, ms |
| --- | --- | ---: | ---: | ---: | ---: |
| First | D | 40.64 | 38.07 | 41.30 | 2.57 |
| First | 2−2ε | 34.45 | 33.65 | 47.83 | 0.80 |
| Repeat | D | 34.30 | 31.31 | 35.46 | 2.99 |
| Repeat | 2−2ε | 29.64 | 28.71 | 40.68 | 0.93 |

The symbolic-D batch saved 6.3% and 8.7% of its end-to-end wall time. The conversion phase itself saved 2.53 ms of thread CPU per batch (36.0%). The [resource tables](final-conversion-resources.md) and [CSV](dirac-form-conversion2-m3.csv) report both runs for all fixtures. The [batch profile](profile-batch.md#direct-conversion-of-packed-powers-and-exact-coefficients) describes the direct phase measurements.

Whole-process CPU in repeated in-memory runs varied on the shared host. An exploratory run of four processes per build, 32 batches per process, gave medians of 24.94 ms before and 26.35 ms after per batch. A follow-up used the same driver binary for both libraries, alternated their order in successive pairs, and measured eight batches per process. After two warmup pairs, the new build used less CPU in 13 of 16 pairs, saving a median paired 1.61 ms per batch. Both repeated drivers reread the input on each iteration.

## Grouped-word accumulation

The accumulator reuses prepared scalar weights and index counts between distinct gamma words. The following process wall times compare the previous Spinach build (`28de7e3`), the new accumulator, and serial FORM 5.0.2 on Apple M3. Each entry is the median of five interleaved measurements after a warmup. Both runs passed all 15 exact symbolic comparisons.

| Run | Dimension | Previous Spinach, ms | New Spinach, ms | FORM, ms | Spinach time saved, ms |
| --- | --- | ---: | ---: | ---: | ---: |
| First | D | 41.29 | 38.84 | 46.18 | 2.45 |
| First | 2−2ε | 47.78 | 41.95 | 63.64 | 5.83 |
| Repeat | D | 43.91 | 37.05 | 47.35 | 6.86 |
| Repeat | 2−2ε | 44.07 | 36.44 | 58.71 | 7.63 |

The 8,192-term symbolic-D fixture saved 5.9% and 15.6% of its end-to-end wall time on the shared host. A second comparison ran eight symbolic-D batches per process with the same driver executable and switched the linked Spinach library. After two warmup pairs, the new build used less CPU in all 16 measured pairs. The median paired saving was 4.75 ms per batch. The [profile](profile-batch.md#grouped-word-accumulation) measures word accumulation separately. The [CPU and memory tables](word-accumulation-resources.md) and [timing CSV](dirac-form-word-accumulation-m3.csv) cover all fixtures.

## Generator-label lookup

Two complete 15-fixture suites compared the short-label tables with the previous reducer and serial FORM 5.0.2 on Apple M3. Both suites gave zero symbolic difference on every fixture. Below are the five-sample wall medians for the batch, followed by a 31-sample repeat on the batch alone. The control used the reducer at `4bf1bb9` (identical to `6e5a0b2`) linked with the same remaining release objects as the candidate.

| Run | Dimension | Previous Spinach, ms | New Spinach, ms | FORM, ms | Spinach time saved, ms |
| --- | --- | ---: | ---: | ---: | ---: |
| First | D | 22.73 | 22.08 | 30.74 | 0.65 |
| First | 2−2ε | 20.69 | 20.85 | 36.32 | -0.16 |
| Repeat | D | 20.85 | 24.48 | 29.46 | -3.63 |
| Repeat | 2−2ε | 20.80 | 19.35 | 34.47 | 1.45 |
| Focused (31) | D | 20.94 | 20.12 | 28.18 | 0.82 |
| Focused (31) | 2−2ε | 21.35 | 20.67 | 36.27 | 0.68 |

The two short symbolic-D runs disagreed on the whole-process saving. In a separate comparison using the same driver binary and eight batches per process, 15 of 16 measured pairs favored the candidate, saving a median paired 0.50 ms of CPU time per batch. See the [resource tables](generator-lookup-resources.md), [timing CSV](dirac-form-generator-lookup-m3.csv), and [lookup and accumulation profiles](profile-batch.md#short-generator-labels). A [standalone Metal experiment](metal-label-lookup.md) measured the host packing and dispatch costs of sending this lookup to the M3 GPU.

## Reproducing historical builds

The reports identify the original development commits. To build the corresponding reducer from the integrated history, use the revision in the second column.

| Recorded revision | Integrated revision |
| --- | --- |
| `c53dfc8` | `08101a4` |
| `d306ca4` | `7de8892` |
| `3c64923` | `6813cc5` |
| `b4c3b05` | `007366a` |
| `a02f518` | `669da90` |
| `e315bad` | `633e152` |
| `cda27dd` | `f1d187c` |
| `602a3e3` | `65764bc` |
| `e296007` | `d57031b` |
| `34adfd0` | `9ea1501` |
| `28de7e3` | `988c11e` |
| `0df80dc` | `6e5a0b2` |

## Hash grouping of identical gamma words

Replacing the ordered word map with a hash table reduced CPU spent grouping the 8,192-term symbolic-D input from 4.741 to 0.869 ms. Across 36 fresh-process comparisons on M3, Spinach used less CPU than the previous release build in every block, with a median paired saving of 5.58 ms. Spinach also used less CPU and peak memory than serial FORM in every block on this batch. FORM won both metrics in all 36 blocks on the single 12-slash trace. Both full benchmark runs verified all 15 symbolic differences. See the [resource tables and paired comparisons](hash-grouping-resources.md) and [reducer phase profile](profile-batch.md#hash-grouping-of-identical-words).
