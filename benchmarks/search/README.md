# Exact amplitude search

[Worked PDF](report.pdf) · [LaTeX](report.tex) · [Raw measurements](apple-m3.csv) · [API and CLI](../../docs/reference/search-cli.md)

## Inputs and conventions

The three [inputs](inputs/) and [MIT license](inputs/LICENSE) are byte-for-byte copies from [spinor-simplify at 2a1e426](https://github.com/zhang1739331757-ai/1_spinor_mcts/tree/2a1e426c706b95df1b1bfe36ece6131b48cc88ed). No upstream implementation or weights are included. The YAML example is a reformatted import of the first packet.

| Packet | Upstream directory | Helicity | Independent reference | Extra guards |
|---|---|---|---|---:|
| e100_plateau11.json | legacy_demos/case_sec42_e100_nonmonotonic/inputs | --+++ | PT(1,2) | 11 |
| feyncalc5.json | examples/inputs | -+-++ | −8 PT(1,3) | 14 |
| tree6_nmhv_split.json.gz | examples/inputs | ---+++ | Half the two-residue split-helicity formula in the test | 44 |

PT uses a cyclic angle denominator ending in ⟨51⟩. The sign and factor of eight for FeynCalc agree with Eq. 23 of [Heinrich, Xu and Zhang](https://arxiv.org/abs/2612.37832). Square brackets are reversed dotted determinants, with sᵢⱼ = ⟨ij⟩[ji]. All three packets declare one all-outgoing relation. The [test](../../tests/test_amplitude_identities.cpp) proves both five-point identities on a generic symbolic chart. It independently checks the six-point normalization at two exact rational points. Every accepted transformation is checked by symbolic replay. No reference amplitude is passed to the solver.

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

Change the packet name to repeat on the other sources. Normal tests run both five-point benchmarks at full budget and cap the six-point case at 100 candidates per mode. The environment flag above enables the full 4,000 for that test. To rebuild the report run `latexmk -pdf -outdir=build/search benchmarks/search/report.tex` from the repository root.

## Matched comparison

Apple M3, macOS 27.3 arm64, Apple Clang 21, Meson 1.12.1 release, GiNaC 1.8.10, CLN 1.3.7. Three fresh serial processes per row. All have the same 60 s process timeout. The legacy reducer makes one contextual call and has no candidate budget. Both new modes get 4,000 attempted local rewrites, depth 48, growth 2 and seed 0. Exploration keeps 32 pending states. Timings are separate medians for process CPU and elapsed time around the reducer, including proof construction and replay when applicable. They exclude startup, decoding, initial and final metric collection, and printing. Memory is median process peak RSS, including setup. A term is one collected Laurent summand after distributing products while leaving polynomial poles in denominators. Factoring cannot hide terms.

| Input | Method | Terms | Candidates | CPU ms | Wall ms | Peak KiB | Stop |
|---|---|---:|---:|---:|---:|---:|---|
| Plateau | Legacy | 11 → 11 | — | 0.27 | 0.29 | 4,480 | One call |
| Plateau | Greedy | 11 → 11 | 35 | 1.91 | 1.96 | 4,848 | Greedy stop |
| Plateau | Search | 11 → 1 | 454 | 20.61 | 20.92 | 5,536 | Term target |
| FeynCalc | Legacy | 60 → 60 | — | 1.95 | 2.15 | 5,136 | One call |
| FeynCalc | Greedy | 60 → 6 | 2,908 | 120.51 | 124.10 | 8,048 | Greedy stop |
| FeynCalc | Search | 60 → 1 | 3,217 | 238.16 | 250.58 | 16,064 | Term target |
| Split six | Legacy | 634 → 634 | — | 49.65 | 51.06 | 10,560 | One call |
| Split six | Greedy | 634 → 625 | 4,000 | 946.77 | 980.98 | 28,992 | Candidate limit |
| Split six | Search | 634 → 625 | 4,000 | 2,893.44 | 3,008.78 | 75,568 | Candidate limit |

Search spends more time and memory maintaining alternatives. With the default 2,000 candidates and depth 16, both new modes stopped at 25 terms on FeynCalc and 628 on split six. At the larger budget the six-point run still spends all its candidates after just three local contractions. It does not implement the paper's spinor-basis reduction or grouped channel search. The paper's Table 4 reports 634 → 82 direct, then 74 learned or 76 uniform at a different budget. Section 4.2 starts with 100 terms and prepares the 11-term plateau separately. We start at 11. Section 4.6 takes a different three-loop cut from 134,577 to 1,889, then changes representation to 85 before learned runs reach 12 or 9. We did not run that cut.

## Learned ranking

The authors explicitly license four checkpoints under MIT in their [notices](https://github.com/zhang1739331757-ai/1_spinor_mcts/blob/2a1e426c706b95df1b1bfe36ece6131b48cc88ed/THIRD_PARTY_NOTICES.md). The [V4 network](https://github.com/zhang1739331757-ai/1_spinor_mcts/blob/2a1e426c706b95df1b1bfe36ece6131b48cc88ed/src/spinor_simplify/core/kernel/position_network.py) expects a shared graph and 46 action features, including occurrence and horizon information. Importing a source tree does not reproduce the action set, node identities or candidate attention groups. A faithful offline adapter would have to establish an action correspondence and batch the competing moves. Per-candidate Python inference would also serialize thousands of trees. Given this mismatch and the measured five-point closures, we supply only the optional C++ ranking callback. No inference or model performance is claimed.

## Physical checks

The [cluster fixture](../../tests/test_amplitude_identities.cpp) implements Eqs. A.1, A.3, B.1 and a seven-point E.3 check of [Prygarin et al.](https://arxiv.org/abs/2612.46098). Their [ancillary archive](https://arxiv.org/src/2612.46098) includes stored numerical checks in `anc/01_displays/displays_output.txt`. We used independent momenta and exact arithmetic. See the report for crossing, the finite-gap ratio and the telescoping sum. This checks kinematics only.
