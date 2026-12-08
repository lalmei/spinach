# Closed fermion traces against FORM

From the Spinach repository root, build a release library and run the matched single-process workloads on macOS or Linux. The runner needs Python 3, a C++17 compiler, pkg-config, GiNaC, and a serial FORM executable. Pass an absolute path with `--form` when FORM is outside `PATH`.

```sh
meson setup --buildtype release build-dirac
meson compile -C build-dirac
python3 benchmarks/dirac_bench.py --build build-dirac --batch 8192 --samples 5
```

Both engines receive the same ordered gamma words, mass powers, and signed coefficients. Each timed invocation processes an entire case. The runner measures wall time from starting the executable through exit, including input parsing, trace reduction, and collection of the exact sum. It compiles the C++ driver once and checks symbolic equality before timing. Timed processes suppress result printing. The CSV gives the median wall time of five runs after one warmup, alternating engine order, and the largest peak resident memory across those runs. FORM can collect repeated input words during its initial sort. Spinach's driver reduces each input word before collecting the sum.

## Workloads

- The contracted check evaluates `tr(γμ slash(p) γ^μ slash(q))` in symbolic D and at D = 2 − 2ε.
- Distinct-slash traces range from four to twelve off-shell momenta. Twelve slashes generate 10,395 distinct scalar-product monomials.
- The massive polarization numerator uses γμ (slash(l) + m) γν (slash(l + q) + m), retaining both free indices. Each axial vertex inserts γ5 after the gamma matrix. Both axial vertices use the same prescription, either paired anticommuting γ5 or HV.
- The odd-HV cases use γ5 = i slash(e0) slash(e1) slash(e2) slash(e3) with an ordered orthonormal (+−−−) frame. They exercise orientation, a D-dimensional index contraction across four frame slashes, and four generic off-shell slash insertions.
- The seeded mixed batch draws slash labels from six off-shell momenta and combines integer weights, mass powers, adjacent and separated contractions with up to two dummy indices, and paired anticommuting γ5 in half its words. The batch is synthetic. Its input is a sum of numerator terms after rule insertion.

For each case the runner translates Spinach's reduced tensor atoms to FORM syntax and requires the exact expanded difference against FORM's own `TraceN` result to vanish. For paired anticommuting γ5, FORM reduces the paired built-in insertions. For HV, FORM traces the expanded frame definition and applies orthonormality. The `eps` rows specialize the Lorentz dimension to 2 − 2ε with tr(1) = 4. In the C++ process ε is supplied in the dimension argument. FORM substitutes it after `TraceN`. Physical HV benchmarks use symbolic D.

## Recorded run

[Full benchmark output](dirac-form-m3.csv) records Apple M3 arm64, Apple clang 21.0.0, optimization level 3, GiNaC 1.8.10 and serial FORM 5.0.2. Small single-numerator timings include process startup. The twelve-slash and 8,192-word cases exercise large expressions and batch throughput, respectively.
