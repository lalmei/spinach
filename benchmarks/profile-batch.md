# Profile of 8,192 mixed fermion traces

The fixture is the seeded `mixed-batch,D` numerator sum from `dirac_bench.py`. Spinach reads the rows into memory on each iteration, groups identical gamma words, and reduces the symbolic sum. FORM reads and compiles the same generated expression on each iteration, runs `TraceN` and `Contract`, sorts it, and drops the result. Both drivers suppress coefficient printing. macOS `sample` recorded the main thread at a requested one-millisecond interval for three seconds on Apple M3. The two engines were sampled in separate runs. Percentages taken within a reducer describe the distribution of its sampled time. The interleaved single-job wall times in the benchmark include process startup.

## Before compact native monomials

With the direct-emission library from `3c64923`, Spinach spent 2,247 of 2,299 sampled main-thread stacks (97.7%) inside `reduce_dirac_sum`. Of those 2,247 stacks, 1,929 (85.8%) were in per-word trace evaluation. That included 1,059 (47.1% of reducer samples) in the recursive emitter and 693 (30.8%) in the ensuing per-word GiNaC sum constructor. Another 138 (6.1%) were in `GiNaC::add::expand` directly under the batch reducer.

## With native monomial collection

The reducer occupied 2,137 of 2,309 samples (92.6%). Recursive pairing and collection accounted for 1,645 of those 2,137 samples (77.0%). Final conversion to GiNaC, including expansion, accounted for 233 (10.9%). These two paths are disjoint.

Within the 1,645 recursive samples, 505 (30.7%) entered `GiNaC::operator+=` directly beneath the emitter. Equal native monomial keys still need exact coefficient addition. Another 256 (15.6%) entered `operator new` directly, 149 (9.1%) entered `_xzm_free_main`, and 127 (7.7%) entered `memmove`. These exclusive entry counts identify coefficient addition and temporary storage as remaining costs. Inlining prevents accurate allocation counts by source line. The different profiles use independent denominators, so the interleaved benchmark supplies the elapsed-time comparison.

## FORM 5.0.2

Of 2,536 main-thread stacks, 1,370 (54.0%) were in `DoExecute`, 812 (32.0%) in `CompileStatement`, and 324 (12.8%) in `LoadStatement`. Within execution, 701 of 1,370 stacks (51.2%) included `TraceN` and 535 (39.1%) included `EndSort`. This fixture contains thousands of short input rows, so reading and compiling the input accounts for more of FORM's time than in the twelve-slash profile.

## Checked integer coefficient accumulation

The baseline here is the native monomial reducer from `b4c3b05`. The candidate keeps a running machine integer when the coefficient and its updated total fit, and promotes to exact GiNaC arithmetic when needed. Both native profiles used the same release configuration and the same symbolic-D batch.

| Sampled path | Baseline | Checked accumulator |
| --- | ---: | ---: |
| Batch reducer / main thread | 2,099 / 2,267 (92.6%) | 2,066 / 2,275 (90.8%) |
| Recursive pairing and collection / reducer | 1,595 / 2,099 (76.0%) | 1,439 / 2,066 (69.7%) |
| Final conversion / reducer | 230 / 2,099 (11.0%) | 297 / 2,066 (14.4%) |
| Direct calls into GiNaC coefficient addition / recursion | 475 / 1,595 (29.8%) | 0 / 1,439 (0%) |

No candidate stack inside the emitter included `GiNaC::operator+=`. The signed integer weights in this fixture exercise the native path. In the candidate sample, 265 of the 1,439 recursive samples entered `operator new` directly (18.4%), 234 entered `pair_factor` (16.3%), 216 entered `_xzm_free_main` (15.0%), and 177 entered `memmove` (12.3%). These entry paths are disjoint. Sample shares identify where time is spent within each build. The interleaved benchmark measures the change in elapsed time.

In the repeated FORM profile, 1,427 of 2,561 main-thread samples (55.7%) were in execution. Compiling statements accounted for 779 samples (30.4%) and loading them for 323 (12.6%). Within execution, 746 of 1,427 samples were in `TraceN` (52.3%) and 544 were in `EndSort` (38.1%).

## Reusable pairing storage

The baseline was `a02f518`, which already accumulated small integer coefficients natively. Both native release builds ran the seeded 8,192-word symbolic-D workload. For this comparison the sampler attached after warmup. Storage rows count the outermost identifiable allocation, release, or copy routine below the recursive emitter, with each sample assigned to at most one row. Inlined copies are only visible when the compiler emits a recognizable copy routine.

| Sampled path | Previous reducer | Reusable storage |
| --- | ---: | ---: |
| Pairing and collection / reducer | 1,375 / 2,068 (66.5%) | 1,059 / 2,020 (52.4%) |
| Final conversion / reducer | 195 / 2,068 (9.4%) | 442 / 2,020 (21.9%) |
| Allocation / recursion | 248 / 1,375 (18.0%) | 13 / 1,059 (1.2%) |
| Release / recursion | 451 / 1,375 (32.8%) | 9 / 1,059 (0.8%) |
| Memory copying / recursion | 106 / 1,375 (7.7%) | 129 / 1,059 (12.2%) |

Together these storage paths fell from 805/1,375 (58.5%) to 151/1,059 (14.3%) of recursive samples. The largest identified direct call from the emitter in the candidate was pair-factor lookup with 329/1,059 samples (31.1%). Insertion into the product vector accounted for another 141/1,059 (13.3%). The insertion path can include copying, so its share overlaps the memory-copy row.

An additional untimed macOS run interposed the throwing scalar C++ `operator new(size_t)` on the benchmark runner and its libraries. For one complete batch the baseline made 1,301,722 visible calls requesting 37,501,412 bytes; the candidate made 241,957 calls requesting 15,872,488 bytes. The counts include initialization and input parsing. Requested bytes accumulate over the lifetime of the process and differ from peak resident memory.

The repeated FORM run recorded 2,512 main-thread samples. Execution accounted for 1,295 (51.6%), statement compilation for 900 (35.8%), and statement loading for 264 (10.5%). Within execution, 700 samples (54.1%) were in `TraceN` and 485 (37.5%) in `EndSort`.

The allocation probe can be reproduced on macOS from the repository root after preparing the batch and runner as described below. `DYLD_INSERT_LIBRARIES` is set for just the untimed process.

```sh
c++ -std=c++17 -O2 -dynamiclib benchmarks/profile-batch-allocations.cpp \
    -o "$work/probe.dylib"
DYLD_INSERT_LIBRARIES="$work/probe.dylib" "$work/runner" "$work/batch" D time
```

## Pair-factor lookup

The baseline was `e315bad`. The candidate uses a direct table for small generator IDs and a sparse fallback. The input, compiler settings, and sampling interval were the same in both runs.

| Sampled path | Previous pair cache | Direct table |
| --- | ---: | ---: |
| Batch reducer / main thread | 1,891 / 2,234 (84.6%) | 1,869 / 2,213 (84.5%) |
| Pairing and collection / reducer | 942 / 1,891 (49.8%) | 707 / 1,869 (37.8%) |
| Direct entry to `pair_factor` / pairing and collection | 306 / 942 (32.5%) | 56 / 707 (7.9%) |
| Final conversion / reducer | 510 / 1,891 (27.0%) | 471 / 1,869 (25.2%) |

An untimed baseline run counted one request at each call to `pair_factor` and one miss whenever the map lacked the pair. There were 646,151 requests, including 646,128 hits (99.996%) and 23 misses. An independent untimed count on the candidate found the same request and miss totals, with all requests served by the direct table. The release disassembly still shows both emitter call sites calling the candidate's `pair_factor` symbol. The sampled share in that function fell from 16.2% to 3.0% of reducer samples. These inclusive samples cover both hit and miss handling. The counters establish their frequencies.

In the candidate emitter, 142/707 samples (20.1%) entered product-vector insertion directly and 91/707 (12.9%) entered `memmove` directly. Inlining folds parts of product maintenance and pairing into the emitter itself. These percentages describe the source paths visible in the stacks. The interleaved benchmark gives the elapsed-time comparison.

In serial FORM, execution accounted for 1,314/2,505 main-thread samples (52.5%), statement compilation for 861 (34.4%), and loading for 308 (12.3%). Within execution, 686/1,314 samples included `TraceN` (52.2%) and 469 included `EndSort` (35.7%).

## Product multiplicities

The baseline for this comparison is `cda27dd`. The candidate uses two bits per factor to carry small multiplicities in a 64-bit key. The disjoint row for insertion or copying counts a sampled stack once if it contains product insertion, vector insertion, or a recognized copy routine anywhere under the recursive emitter.

| Sampled path | Sorted vector | Packed multiplicities |
| --- | ---: | ---: |
| Pairing and collection / reducer | 828 / 1,963 (42.2%) | 550 / 1,866 (29.5%) |
| Insertion or copying / recursion | 267 / 828 (32.2%) | 30 / 550 (5.5%) |
| Recognized copy routine / recursion | 175 / 828 (21.1%) | 0 / 550 (0%) |
| Final conversion / reducer | 531 / 1,963 (27.1%) | 673 / 1,866 (36.1%) |

Untimed counters traced the same 296,917 completed pairings in both builds. The previous reducer inserted and removed a factor 649,920 times each. Measuring the suffix length at insertion and erase showed 421,534 nonempty shifts in each direction, totaling 1,266,686 four-byte ID moves. The candidate handled all 649,920 insertion/undo pairs and all 4,757 initial coefficient factors with packed counts. The overflow vector received zero insertions on this fixture. These counters measure the path updates during tracing. Final conversion still materializes products from the packed keys.

In the candidate sample, 30 recursive stacks entered the packed insertion helper. Inlining prevents attribution of a separate percentage to each count update and undo. Finalization was the larger of the two measured reducer stages. Of its 673 stacks, 227 (33.7%) entered `GiNaC::add::expand` directly and another 340 (50.5%) entered GiNaC expression, sum, or product constructors directly. A change in share can reflect time saved elsewhere; the interleaved wall-clock run measures the effect on the full job.

The repeated serial FORM profile recorded 1,349/2,490 main-thread samples in execution (54.2%), 795 in compilation (31.9%), and 320 in loading (12.9%). Within execution, 697/1,349 samples included `TraceN` (51.7%) and 541 included `EndSort` (40.1%).

## Final GiNaC conversion

The baseline for this comparison is `602a3e3`. Both release builds reduced the same 8,192 symbolic-D input terms and returned 4,448 summands after collection.

| Sampled path | Previous final conversion | Revised final conversion |
| --- | ---: | ---: |
| Conversion / batch reducer | 655 / 1,839 (35.6%) | 384 / 1,851 (20.7%) |
| Recursive pairing / batch reducer | 551 / 1,839 (30.0%) | 671 / 1,851 (36.3%) |
| Expansion as first GiNaC call / conversion | 220 / 655 (33.6%) | 1 / 384 (0.3%) |
| Expression, sum, or product construction as first GiNaC call / conversion | 343 / 655 (52.4%) | 153 / 384 (39.8%) |

Read each GiNaC stack from the conversion entry toward its leaf. The first GiNaC frame identifies one entry path per sampled stack, so expansion and construction shares are disjoint even when expansion subsequently constructs more GiNaC objects. In the candidate, 214 of the 384 conversion stacks (55.7%) reached the nested conversion of the collected polynomial monomials. The report counts the outermost finalizer once even where the release compiler inlined the surrounding helpers. The 153 constructor-entry samples split into 71 for `ex::construct_from_basic`, 46 for `mul::mul`, and 36 for `add::add`. The one sampled expansion call entered `mul::expand`. The implementation expands distinct composite factors as needed.

An independent phase measurement used two diagnostic builds with a monotonic clock immediately around `trace.finish()` at the end of `reduce_dirac_sum`. The timer included returning the final GiNaC expression and excluded input parsing, pairing, and later destruction by the caller. Both builds recorded the nonempty batch only. Each process ran 12 repetitions with the first discarded. The median duration fell from 10.34 ms to 4.705 ms, a 54.5% reduction. The uninstrumented benchmark supplies the complete process timings.

FORM's repeat profile recorded 2,555 main-thread samples. Execution accounted for 1,353 (53.0%), statement compilation for 804 (31.5%), and loading for 370 (14.5%). Within execution, 716/1,353 samples included `TraceN` (52.9%) and 532 included `EndSort` (39.3%).

## Recursive pairing shortcuts

The baseline is `e296007`. The release candidate emits the last pair directly and recognizes matching ends and dummy-index sandwiches across the trace boundary. The same 8,192 symbolic-D inputs produced 4,943 collected words and 4,448 output summands in both builds.

| Sampled path | Previous recursion | Revised recursion |
| --- | ---: | ---: |
| Reducer / main thread | 1,774 / 2,260 (78.5%) | 1,513 / 2,229 (67.9%) |
| Word accumulation / reducer | 942 / 1,774 (53.1%) | 470 / 1,513 (31.1%) |
| Recursive emitter / reducer | 658 / 1,774 (37.1%) | 74 / 1,513 (4.9%) |
| Final GiNaC conversion / reducer | 361 / 1,774 (20.3%) | 449 / 1,513 (29.7%) |

Word accumulation includes the recursive emitter. Each row counts the outermost matching frame once per stack, including work inlined into it. The candidate's 470 accumulation samples included 99 entering GiNaC division directly, 76 entering the tree lookup for tagged gamma labels, and 74 entering the recursive emitter. Within those 74 emitter stacks, 41 entered monomial collection directly. The profile leaves GiNaC conversion and work outside the emitter in word accumulation as the larger measured paths.

An independent counter run on one symbolic-D batch recorded 736,013 emitter entries before and 36,836 after (95.0% fewer). The counter included root and empty calls. Counting each call to `sum_.append(product_, ...)` inside `Trace::emit` gave 296,917 signed contributions before and 19,597 after (93.4% fewer). Multiple contributions can combine or cancel in the same output monomial.

Two diagnostic builds bracketed the loop over collected words in `reduce_dirac_sum`, immediately after grouping and before `trace.finish()`. The measured phase includes coefficient preparation, word validation, pairing and monomial accumulation. Using `clock_gettime_nsec_np(CLOCK_THREAD_CPUTIME_ID)`, median thread CPU time per batch fell from 23.13 ms to 10.01 ms (56.7%). Separate builds with a monotonic wall clock measured 31.88 ms and 13.30 ms (58.3%). Each comparison ran four processes in candidate, baseline, baseline, candidate order, discarding the first of 24 iterations in each process and pooling the remaining 46 per build. Wall time varied with host scheduling. Use the uninstrumented benchmark for the whole-job comparison against FORM.

Serial FORM recorded 1,364/2,534 main-thread samples in execution (53.8%), 817 in statement compilation (32.2%), and 320 in loading (12.6%). Within execution, 710/1,364 stacks included `TraceN` (52.1%) and 536 included `EndSort` (39.3%).

## Direct conversion of packed powers and exact coefficients

Against `34adfd0`, the median CPU time to turn the native sum into a GiNaC expression fell **36.0%, from 7.012 ms to 4.485 ms per symbolic-D batch**. Both builds returned 4,448 summands from 4,943 collected words on every iteration. The conversion savings of 2.527 ms per batch apply to the measured phase alone.

The probe took the calling thread's CPU time with `clock_gettime_nsec_np(CLOCK_THREAD_CPUTIME_ID)` immediately before and after the last `trace.finish()` in `reduce_dirac_sum`. This interval covers native polynomial expansion and collection, GiNaC product and sum construction, and the return of the expression. The caller destroys the result after the interval. Four release-optimized diagnostic processes ran in candidate, baseline, baseline, candidate order. Each repeated the batch 32 times. Discarding the first iteration of each process left 62 timings per build. The per-process medians were 4.51, 6.87, 7.19 and 4.46 ms, respectively.

| Sampled path | Previous conversion | Direct conversion |
| --- | ---: | ---: |
| Conversion / reducer | 283 / 1,318 (21.5%) | 235 / 1,295 (18.1%) |
| Word accumulation / reducer | 388 / 1,318 (29.4%) | 421 / 1,295 (32.5%) |
| GiNaC sum, product, or expression constructor as first GiNaC call / conversion | 109 / 283 (38.5%) | 159 / 235 (67.7%) |
| `GiNaC::operator*` as first GiNaC call / conversion | 17 / 283 (6.0%) | 0 / 235 (0%) |

The uninstrumented release profiles count the outermost finalizer once, including its nested finalization of expanded monomials. Reading from that outer frame toward the leaf, the candidate's first GiNaC constructor was `add::add` in 87 samples, `ex::construct_from_basic` in 37, and `mul::mul` in 35. GiNaC construction now accounts for about two thirds of the measured conversion stacks. The phase clock captures the absolute improvement despite the changing shares.

Serial FORM spent 1,387/2,430 main-thread samples in execution (57.1%), 725 in compilation (29.8%) and 292 in loading (12.0%). Within execution, 744/1,387 samples included `TraceN` (53.6%) and 546 included `EndSort` (39.4%).

## Grouped-word accumulation

Against `28de7e3`, median thread CPU time for the loop over 4,943 collected words fell **58.2%, from 8.859 ms to 3.703 ms**. All measured reductions of the 8,192-term symbolic-D batch returned 4,448 summands. The timer starts immediately before the loop and stops before `trace.finish()`. It includes coefficient expansion, word validation, weight preparation, recursive pairing and monomial accumulation. Grouping the input words and constructing the final GiNaC sum fall outside the interval.

A separate instrumented batch counted 4,861 prepared-weight lookups after 82 words cancelled during grouping. The final map recorded 66 misses, one per distinct nonzero weight, and 4,795 hits (98.6%). A direct-slot prototype had 2,472 misses on the same batch because colliding weights evicted each other.

The diagnostic builds used `clock_gettime_nsec_np(CLOCK_THREAD_CPUTIME_ID)` and ran 32 batches per process. We discarded the first iteration of each process and pooled 62 observations per build. In candidate, baseline, baseline, candidate order the four process medians were 3.529, 8.655, 9.091 and 4.088 ms. Both diagnostic binaries were measured in the same run with the final bounded weight map in the candidate.

| Sampled path | Previous accumulation | Revised accumulation |
| --- | ---: | ---: |
| Word accumulation / reducer | 541 / 1,496 (36.2%) | 221 / 1,229 (18.0%) |
| Recursive emitter / word accumulation | 96 / 541 (17.7%) | 83 / 221 (37.6%) |
| GiNaC division anywhere under word accumulation | 107 / 541 (19.8%) | 2 / 221 (0.9%) |
| Direct generator-label tree lookup / word accumulation | 84 / 541 (15.5%) | 87 / 221 (39.4%) |
| Final conversion / reducer | 308 / 1,496 (20.6%) | 305 / 1,229 (24.8%) |

In the revised accumulator, 87 of 221 stacks entered the generator-label lookup directly, 84 entered `emit_word` (including its 83 recursive emitter samples), and five entered `prepare_weight` on a cache miss. The baseline performed weight preparation inline, so the division row counts stacks at any depth in both builds. Lookup and emission together account for 77.4% of the candidate's accumulation samples. Final GiNaC conversion was the larger of the two measured reducer stages.

Serial FORM recorded 1,373/2,515 main-thread samples in execution (54.6%), 791 in compilation (31.5%) and 313 in loading (12.4%). Within execution, 711/1,373 samples included `TraceN` (51.8%) and 538 included `EndSort` (39.2%).

## Short generator labels

Against `0df80dc`, the 8,192-term symbolic-D batch spent **24.7% less thread CPU in the grouped-word loop**, from 2.402 ms to 1.808 ms. This interval covered all 4,943 collected words and excluded input grouping and final GiNaC conversion. Every measured run returned 4,448 summands.

A separate diagnostic build recorded each factor passed to `generator_id` during normal reduction. After recording, it replayed all 37,308 calls in order against a fresh trace and summed the returned IDs. Both versions produced the checksum 104,293 each time. One pair of thread CPU clock reads bracketed the complete replay, which included cold insertions, subsequent lookups and the checksum. Recording, trace construction and destruction were outside the interval. Median replay time fell from **0.5993 ms to 0.0538 ms (91.0%, 11.1× faster)**. Replay traverses a contiguous recorded sequence, so its times should be interpreted independently of the grouped loop.

For each diagnostic, four processes ran in candidate, baseline, baseline, candidate order. Dropping the first of each process's 32 iterations left 62 observations per build. The four grouped-loop medians were 1.956, 2.418, 2.363 and 1.706 ms. The four lookup-replay medians were 0.0539, 0.5977, 0.6004 and 0.0538 ms.

| Sampled path | Ordered maps | Short-label tables |
| --- | ---: | ---: |
| Word accumulation / reducer | 244 / 1,356 (18.0%) | 222 / 1,278 (17.4%) |
| Direct label tree lookup / accumulation | 82 / 244 (33.6%) | 0 / 222 (0%) |
| Word emission / accumulation | 123 / 244 (50.4%) | 131 / 222 (59.0%) |
| Final conversion / reducer | 362 / 1,356 (26.7%) | 317 / 1,278 (24.8%) |

The release compiler inlined the short-label table lookup into accumulation. The zero in the tree row counts only visible tree frames. The separate replay captures the remaining cost of resolving IDs. Word emission accounted for more than half the candidate's accumulation samples. Final conversion was larger than accumulation in both release profiles.

Serial FORM recorded 1,387/2,517 main-thread samples in execution (55.1%), 784 in statement compilation (31.1%) and 314 in loading (12.5%). Within execution, 712/1,387 samples included `TraceN` (51.3%) and 560 included `EndSort` (40.4%).

## Reproduce on macOS

With a release build in `build-dirac` and serial FORM on the path, run the following commands in the repository root. The C++ driver's optional last argument repeats the complete workload in one process so the sampler can attach between iterations.

```sh
work=$(mktemp -d)
python3 benchmarks/profile-batch.py "$work" --iterations 256
c++ -std=c++17 -O3 -g benchmarks/dirac_runner.cpp -Iinclude \
    -Lbuild-dirac -Wl,-rpath,"$PWD/build-dirac" -lspinach \
    $(pkg-config --cflags --libs ginac) -o "$work/runner"
cd "$work"
./runner batch D time 256 &
pid=$!
sleep 0.3
sample "$pid" 3 1 -file native.sample
wait "$pid"

form -q mixed.frm &
pid=$!
sleep 0.3
sample "$pid" 3 1 -file form.sample
wait "$pid"
```

For the baseline profile, link the same driver to the saved release library from `3c64923`. The recorded baseline used 24 batch repetitions, which covered the full sampling interval.

## Hash grouping of identical words

The seeded 8,192-term symbolic-D batch contains 4,943 distinct ordered gamma words and produces 4,448 output monomials. Instrumented release builds measured main-thread CPU around grouping, accumulation of the collected words, and construction of the final GiNaC expression. Four fresh processes per build each reduced the batch 21 times. The first reduction in each process was discarded. Input parsing and destruction of the group table and returned expression are outside these timers.

| Median thread CPU per batch (ms) | Ordered map at `de8faa4` | Hash table |
| --- | ---: | ---: |
| Group words and sum coefficients | 4.741 | 0.869 |
| Accumulate grouped traces | 1.542 | 1.460 |
| Construct final GiNaC expression | 2.591 | 2.667 |
| Three phases together | 8.890 | 5.024 |

The combined row takes the median of each batch’s total. Grouping saved 3.872 ms. Final expression construction accounts for about 53% of the profiled reducer time with hashing. The [whole-process measurements](hash-grouping-resources.md) also include input, process startup and teardown.

## GiNaC product construction and final sum

We placed thread CPU timers around the product-building loop and around construction of the final GiNaC sum, including conversion to an evaluated expression. The product interval includes reading factors and coefficients, constructing each product, and appending it to the term vector. Sorting or hashing a product for the first time inside the final sum is charged to that sum. The remaining finalization time includes polynomial expansion, native recollection, and local cleanup. File parsing, grouping gamma words and trace pairing fall outside these timers.

| Workload | Build | Products (ms) | Final sum (ms) | Other finalization (ms) | Total finalization (ms) |
| --- | --- | ---: | ---: | ---: | ---: |
| 8,192 terms, symbolic D | Before | 2.371 | 0.902 | 0.456 | 3.773 |
| 8,192 terms, symbolic D | After | 1.473 | 0.915 | 0.467 | 2.910 |
| Single 12-slash trace | Before | 5.827 | 2.170 | 0.021 | 8.021 |
| Single 12-slash trace | After | 3.406 | 2.160 | 0.024 | 5.649 |

Each entry is a median over 80 warm reductions. Four processes per build ran each fixture 21 times in alternating blocks, discarding the first reduction in each process. The total column takes the median of the per-reduction totals. Each iteration produced 4,448 output terms for the batch and 10,395 for the single trace. Product construction saved 0.898 ms per batch and 2.421 ms per single trace. [Recorded phase times](dirac-product-sum-phases-m3.csv)
