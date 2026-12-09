# CPU time and peak memory for the product and sum construction benchmark

Apple M3 release builds compared with serial FORM 5.0.2. “Before” is Spinach commit `3c42922`. CPU time is median child user plus system time in milliseconds over five interleaved runs after a warmup. Memory is the maximum peak resident set size (RSS) in MiB among those five runs. The measurements include process startup, input parsing, algebra, and final collection. The [CSV](dirac-form-product-sum-m3.csv) also records wall time. Each fixture passed the exact symbolic comparison with FORM before timing.

## First run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 5.46 | 6.03 | 4.41 | 4.0 | 4.0 | 3.7 |
| contracted | 2−2ε | 5.28 | 5.18 | 4.62 | 4.0 | 4.0 | 3.8 |
| slashes-4 | D | 5.19 | 5.37 | 4.03 | 4.1 | 4.0 | 3.6 |
| slashes-6 | D | 5.32 | 5.32 | 3.85 | 4.0 | 4.0 | 3.6 |
| slashes-8 | D | 5.94 | 5.57 | 4.24 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 5.66 | 5.82 | 4.17 | 4.4 | 4.4 | 3.7 |
| slashes-12 | D | 15.01 | 12.95 | 9.48 | 6.9 | 6.8 | 5.6 |
| vector-polarization | D | 6.22 | 4.94 | 3.62 | 4.1 | 4.0 | 3.6 |
| axial-polarization | D | 5.44 | 5.37 | 4.05 | 4.1 | 4.0 | 3.7 |
| axial-polarization-HV | D | 5.48 | 5.84 | 4.98 | 4.3 | 4.2 | 3.9 |
| odd-gamma5-HV | D | 4.95 | 5.11 | 3.94 | 4.0 | 4.0 | 3.8 |
| odd-gamma5-HV-D | D | 5.46 | 5.41 | 3.86 | 4.1 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 5.25 | 5.64 | 4.02 | 4.1 | 4.1 | 3.7 |
| mixed-batch | D | 21.07 | 21.43 | 39.59 | 9.8 | 9.8 | 10.7 |
| mixed-batch | 2−2ε | 21.91 | 20.92 | 46.49 | 9.3 | 9.3 | 13.2 |

## Repeat run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 5.25 | 4.99 | 3.54 | 4.0 | 4.0 | 3.6 |
| contracted | 2−2ε | 5.85 | 5.74 | 3.70 | 4.1 | 4.0 | 3.8 |
| slashes-4 | D | 5.27 | 5.70 | 3.67 | 4.0 | 4.1 | 3.6 |
| slashes-6 | D | 5.30 | 5.23 | 4.39 | 4.0 | 4.1 | 3.6 |
| slashes-8 | D | 5.85 | 5.44 | 3.60 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 6.02 | 4.91 | 4.15 | 4.4 | 4.4 | 3.7 |
| slashes-12 | D | 15.07 | 12.23 | 8.92 | 7.0 | 6.9 | 5.6 |
| vector-polarization | D | 5.19 | 5.50 | 4.05 | 4.1 | 4.1 | 3.6 |
| axial-polarization | D | 6.24 | 5.26 | 4.59 | 4.1 | 4.1 | 3.6 |
| axial-polarization-HV | D | 5.50 | 6.33 | 6.80 | 4.2 | 4.2 | 3.9 |
| odd-gamma5-HV | D | 5.27 | 5.16 | 3.67 | 4.0 | 4.0 | 3.8 |
| odd-gamma5-HV-D | D | 4.51 | 5.17 | 4.08 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 5.99 | 5.42 | 4.06 | 4.1 | 4.0 | 3.8 |
| mixed-batch | D | 22.61 | 24.04 | 38.40 | 9.8 | 9.8 | 10.7 |
| mixed-batch | 2−2ε | 20.84 | 19.36 | 45.20 | 9.4 | 9.3 | 12.8 |

## Fresh-process overview

Medians across 36 three-engine blocks per workload. Each consecutive six blocks used all six engine orders in shuffled order after an initial warmup. Each Spinach process used the same driver executable with the selected release library. The driver checked the actual library path and each build’s exact difference against FORM before timing. Peak RSS here is the median of the individual processes’ peak RSS.

| Workload | Before wall (ms) | After wall (ms) | FORM wall (ms) | Before CPU (ms) | After CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | After RSS (MiB) | FORM RSS (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 8,192 terms, symbolic D | 26.25 | 25.56 | 43.23 | 23.06 | 22.64 | 39.35 | 9.75 | 9.70 | 10.52 |
| 8,192 terms, D = 2−2ε | 26.25 | 24.36 | 52.66 | 22.34 | 21.71 | 48.15 | 9.27 | 9.25 | 12.73 |
| Single 12-slash trace, symbolic D | 26.15 | 23.26 | 17.02 | 20.88 | 17.71 | 12.35 | 6.81 | 6.81 | 5.62 |

[Individual paired measurements](dirac-form-product-sum-paired-m3.csv)

### Paired change in whole-process time

Each saving below subtracts new Spinach from old Spinach within the same block. The 95% median intervals use order statistics of the 36 paired differences, treating blocks as independent. The intervals describe repeat measurements on this fixture and host.

| Workload | Median CPU saving, ms (95% interval) | Blocks using less CPU | Median wall saving, ms (95% interval) |
| --- | ---: | ---: | ---: |
| 8,192 terms, symbolic D | 0.59 (0.12 to 1.51) | 25/36 | 0.91 (−0.69 to 2.59) |
| 8,192 terms, D = 2−2ε | −0.02 (−0.49 to 0.94) | 18/36 | −0.06 (−1.10 to 1.09) |
| Single 12-slash trace | 2.94 (2.01 to 4.13) | 34/36 | 2.85 (0.60 to 5.29) |

On both batches Spinach used less CPU and peak memory than FORM in all 36 blocks. FORM won both measures in all 36 single-trace blocks. The five-sample full-suite repeats both showed higher symbolic-D batch wall time for the candidate than for the baseline. The 36-block interval for that wall-time change includes zero.
