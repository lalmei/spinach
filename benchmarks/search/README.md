# Exact amplitude search

[Worked PDF](report.pdf) · [LaTeX](report.tex) · [Raw measurements](apple-m3.csv) · [API and CLI](../../docs/reference/search-cli.md)

## Inputs and conventions

The three [inputs](inputs/) and [MIT license](inputs/LICENSE) are byte-for-byte copies from [spinor-simplify at 2a1e426](https://github.com/zhang1739331757-ai/1_spinor_mcts/tree/2a1e426c706b95df1b1bfe36ece6131b48cc88ed). No upstream implementation or weights are included. The YAML example is a reformatted import of the first packet.

| Packet | Upstream directory | Helicity | Independent reference | Extra guards |
|---|---|---|---|---:|
| e100_plateau11.json | legacy_demos/case_sec42_e100_nonmonotonic/inputs | --+++ | PT(1,2) | 11 |
| feyncalc5.json | examples/inputs | -+-++ | −8 PT(1,3) | 14 |
| tree6_nmhv_split.json.gz | examples/inputs | ---+++ | Half the two-residue split-helicity formula in the test | 44 |

PT uses a cyclic angle denominator ending in ⟨51⟩. The sign and factor of eight for FeynCalc agree with Eq. 23 of [Heinrich, Xu and Zhang](https://arxiv.org/abs/2612.37832). Square brackets are reversed dotted determinants, with sᵢⱼ = ⟨ij⟩[ji]. All three packets declare one all-outgoing relation. The [test](../../tests/test_amplitude_identities.cpp) proves both five-point identities on a generic symbolic chart. It proves the compact six-point result against the two-residue formula in a second symbolic basis and checks the normalization at two exact rational points. Every accepted transformation is checked by symbolic replay. No reference amplitude is passed to the solver.

The adapter reads plain or gzipped JSON, reconstructs the topologically ordered `spinor-factor-dag-v1` source and extra guards, and translates unsigned all-outgoing relations. It rejects signed momentum flows, auxiliary references and unknown node types. Its `--stream` mode supplies the expression and each extra guard on separate lines to the tests. Only the three known fixtures use that mode and their leg sets are supplied explicitly. Use the default conversion for full YAML-compatible input. The [upstream output](https://github.com/zhang1739331757-ai/1_spinor_mcts/blob/2a1e426c706b95df1b1bfe36ece6131b48cc88ed/examples/reference.md) separates the seal, selected path and attribution. Spinach uses its own single JSON object and requires the trusted source at verification.

## Reproduce

Run at the repository root with Python 3, Meson, Ninja and the CLI dependencies. The benchmark target supports macOS and Linux.

```sh
meson setup build/search --buildtype=release -Dbuild_cli=enabled
ninja -C build/search
ninja -C build/search tests/measure_search
SPINACH_FULL_SEARCH=1 meson test -C build/search --print-errorlogs
python3 benchmarks/search/run.py build/search > build/search/results.csv
python3 benchmarks/search/import_dag.py benchmarks/search/inputs/feyncalc5.json build/search/five.yaml
build/search/spinach search build/search/five.yaml --explore --budget 4000 --depth 48 --growth 2 --seed 0 > build/search/five.json
build/search/spinach verify build/search/five.yaml build/search/five.json
```

For the six-gluon packet, separate the fixed direct pass from the local move budget. Each verify command reads the trusted source in a fresh process.

```sh
python3 benchmarks/search/import_dag.py benchmarks/search/inputs/tree6_nmhv_split.json.gz build/search/six.yaml
build/search/spinach search build/search/six.yaml --budget 0 > build/search/direct.json
build/search/spinach verify build/search/six.yaml build/search/direct.json
build/search/spinach search build/search/six.yaml --explore --budget 4000 --depth 48 --growth 2 --seed 0 > build/search/six.json
build/search/spinach verify build/search/six.yaml build/search/six.json
```

Omit `--explore` on the last search to run greedy reduction. Normal tests run both five-point benchmarks at full budget and cap the six-point case at 100 candidates per mode. The environment flag above enables the full 4,000 for that test. To rebuild the report run `latexmk -pdf -outdir=build/search benchmarks/search/report.tex` from the repository root.

## Matched comparison

Apple M3, macOS 27.3 arm64, Apple Clang 21, Meson 1.12.1 release, GiNaC 1.8.10, CLN 1.3.7. Three fresh serial processes per row. All have the same 60 s process timeout. The legacy reducer makes one contextual call and has no candidate budget. Direct runs the fixed passes with zero local candidates. Greedy and search start from the same preparation and get up to 4,000 attempted local rewrites, depth 48, growth 2 and seed 0. Exploration keeps 32 pending states. Timings are separate medians for process CPU and elapsed time around the reducer, including proof construction and replay when applicable. They exclude startup, decoding, initial and final metric collection, and printing. Memory is median process peak RSS, including setup. A term is one collected Laurent summand after distributing products while leaving polynomial poles in denominators. Factoring cannot hide terms.

| Input | Method | Terms | Candidates | CPU ms | Wall ms | Peak KiB | Stop |
|---|---|---:|---:|---:|---:|---:|---|
| Plateau | Legacy | 11 → 11 | — | 0.25 | 0.25 | 4,496 | One call |
| Plateau | Greedy | 11 → 11 | 35 | 1.70 | 1.70 | 4,800 | Greedy stop |
| Plateau | Search | 11 → 1 | 454 | 17.89 | 17.91 | 5,584 | Term target |
| FeynCalc | Legacy | 60 → 60 | — | 1.39 | 1.39 | 5,120 | One call |
| FeynCalc | Greedy | 60 → 6 | 2,908 | 92.20 | 92.23 | 7,904 | Greedy stop |
| FeynCalc | Search | 60 → 1 | 3,217 | 169.72 | 169.83 | 16,080 | Term target |
| Split six | Legacy | 634 → 634 | — | 38.91 | 38.92 | 10,400 | One call |
| Split six | Direct | 634 → 50 | 0 | 1,481.78 | 1,483.52 | 38,784 | Zero local budget |
| Split six | Greedy | 634 → 40 | 1,983 | 1,538.24 | 1,540.57 | 39,344 | Greedy stop |
| Split six | Search | 634 → 39 | 4,000 | 1,791.47 | 1,793.38 | 55,856 | Candidate limit |

## Why 625 became 39

Previously the two local strategies exhausted 4,000 trials after three accepted moves. They repeatedly enumerated bracket pairs in a sum of more than 600 terms. The pairwise Laurent comparison is only enabled through 32 terms. Increasing the local budget alone leaves the channel structure unused.

The split packet matches the 84 + 151 + 292 + 107 partition of Eq. 34. We first clear each channel's Laurent denominators. A deterministic cost estimate chooses ⟨15⟩ and [24] among disjoint input poles. On that momentum-conserving chart the four channel numerators collect to 66, 26, 72 and 106 monomials. Aligning their denominators gives 1,390 monomials. Exact division removes several factors including [14] and the entire 123 channel pole, leaving 263 monomials. These intermediate polynomial counts use chart coordinates and differ from the expanded bracket metric.

The lift matches products of up to two brackets, subtracts their full polynomial images and converts the residual coordinates back to bracket ratios. This gives 50 native terms before local moves. The maximum inverse powers of ⟨15⟩ and [24] increase from one each to four and three. The same 41 distinct guards remain in force. The verifier checks the cleared difference against zero without repeating the lift. The independent BCFW check uses ⟨15⟩ and [34]. Both modes reach 40 at the default 2,000 candidates and depth 16. The longer search reaches 39 in 17 local moves and stops at its budget.

[Table 4](https://arxiv.org/pdf/2612.37832) gives 634 → 82 direct, then 74 learned or 76 uniform. Our cross-channel cancellation and bracket reconstruction follow a different path. The term metric is comparable, while the algorithms, budgets and runtimes differ. No learned model or BCFW template enters the reduction. With default limits FeynCalc stops at 25 terms. Section 4.2 starts with 100 terms and prepares the 11-term plateau separately. We start at 11. Section 4.6 takes a different three-loop cut from 134,577 to 1,889, then changes representation to 85 before learned runs reach 12 or 9. We did not run that cut.

## Learned ranking

The authors explicitly license four checkpoints under MIT in their [notices](https://github.com/zhang1739331757-ai/1_spinor_mcts/blob/2a1e426c706b95df1b1bfe36ece6131b48cc88ed/THIRD_PARTY_NOTICES.md). The [V4 network](https://github.com/zhang1739331757-ai/1_spinor_mcts/blob/2a1e426c706b95df1b1bfe36ece6131b48cc88ed/src/spinor_simplify/core/kernel/position_network.py) expects a shared graph and 46 action features, including occurrence and horizon information. Importing a source tree does not reproduce the action set, node identities or candidate attention groups. A faithful offline adapter would have to establish an action correspondence and batch the competing moves. Per-candidate Python inference would also serialize thousands of trees. Given this mismatch and the measured five-point closures, we supply only the optional C++ ranking callback. No inference or model performance is claimed.

## Physical checks

The [cluster fixture](../../tests/test_amplitude_identities.cpp) implements Eqs. A.1, A.3, B.1 and a seven-point E.3 check of [Prygarin et al.](https://arxiv.org/abs/2612.46098). Their [ancillary archive](https://arxiv.org/src/2612.46098) includes stored numerical checks in `anc/01_displays/displays_output.txt`. We used independent momenta and exact arithmetic. See the report for crossing, the finite-gap ratio and the telescoping sum. This checks kinematics only.
