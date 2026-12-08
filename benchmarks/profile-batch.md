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
