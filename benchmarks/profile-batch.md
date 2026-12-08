# Profile of 8,192 mixed fermion traces

The fixture is the seeded `mixed-batch,D` numerator sum from `dirac_bench.py`. Spinach reads the rows into memory on each iteration, groups identical gamma words, and reduces the symbolic sum. FORM reads and compiles the same generated expression on each iteration, runs `TraceN` and `Contract`, sorts it, and drops the result. Both drivers suppress coefficient printing. macOS `sample` recorded the main thread at a requested one-millisecond interval for three seconds on Apple M3. The two engines were sampled in separate runs. Percentages taken within a reducer describe the distribution of its sampled time. The interleaved single-job wall times in the benchmark include process startup.

## Before compact native monomials

With the direct-emission library from `3c64923`, Spinach spent 2,247 of 2,299 sampled main-thread stacks (97.7%) inside `reduce_dirac_sum`. Of those 2,247 stacks, 1,929 (85.8%) were in per-word trace evaluation. That included 1,059 (47.1% of reducer samples) in the recursive emitter and 693 (30.8%) in the ensuing per-word GiNaC sum constructor. Another 138 (6.1%) were in `GiNaC::add::expand` directly under the batch reducer.

## With native monomial collection

The reducer occupied 2,137 of 2,309 samples (92.6%). Recursive pairing and collection accounted for 1,645 of those 2,137 samples (77.0%). Final conversion to GiNaC, including expansion, accounted for 233 (10.9%). These two paths are disjoint.

Within the 1,645 recursive samples, 505 (30.7%) entered `GiNaC::operator+=` directly beneath the emitter. Equal native monomial keys still need exact coefficient addition. Another 256 (15.6%) entered `operator new` directly, 149 (9.1%) entered `_xzm_free_main`, and 127 (7.7%) entered `memmove`. These exclusive entry counts identify coefficient addition and temporary storage as remaining costs. Inlining prevents accurate allocation counts by source line. The different profiles use independent denominators, so the interleaved benchmark supplies the elapsed-time comparison.

## FORM 5.0.2

Of 2,536 main-thread stacks, 1,370 (54.0%) were in `DoExecute`, 812 (32.0%) in `CompileStatement`, and 324 (12.8%) in `LoadStatement`. Within execution, 701 of 1,370 stacks (51.2%) included `TraceN` and 535 (39.1%) included `EndSort`. This fixture contains thousands of short input rows, so reading and compiling the input accounts for more of FORM's time than in the twelve-slash profile.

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
