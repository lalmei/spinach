# CPU time and peak memory for the final-sum benchmark

Apple M3 release builds compared with serial FORM 5.0.2. “Before” is Spinach commit `204053d`. CPU time is median child user plus system time in milliseconds over five interleaved runs after a warmup. Memory is the maximum peak resident set size (RSS) in MiB among those five runs. The measurements include process startup, input parsing, algebra, and final collection. The [CSV](dirac-form-final-sum-m3.csv) also records wall time. Each fixture passed the exact symbolic comparison with FORM before timing.

## First run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 3.52 | 3.40 | 2.65 | 4.0 | 4.0 | 3.6 |
| contracted | 2−2ε | 3.54 | 4.01 | 2.67 | 4.0 | 4.0 | 3.8 |
| slashes-4 | D | 3.53 | 3.53 | 2.60 | 4.0 | 4.1 | 3.6 |
| slashes-6 | D | 3.83 | 4.01 | 3.00 | 4.0 | 4.1 | 3.6 |
| slashes-8 | D | 3.45 | 3.60 | 2.58 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 3.75 | 3.54 | 2.63 | 4.5 | 4.6 | 3.7 |
| slashes-12 | D | 7.09 | 6.35 | 6.23 | 7.1 | 7.2 | 5.6 |
| vector-polarization | D | 3.21 | 3.37 | 2.46 | 4.0 | 4.1 | 3.6 |
| axial-polarization | D | 3.23 | 3.13 | 2.40 | 4.1 | 4.1 | 3.6 |
| axial-polarization-HV | D | 3.34 | 3.16 | 2.93 | 4.2 | 4.2 | 3.9 |
| odd-gamma5-HV | D | 3.21 | 3.24 | 2.50 | 4.0 | 4.0 | 3.8 |
| odd-gamma5-HV-D | D | 2.92 | 3.04 | 2.33 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 3.06 | 3.13 | 2.30 | 4.0 | 4.1 | 3.7 |
| mixed-batch | D | 13.94 | 13.84 | 26.10 | 9.8 | 9.8 | 10.5 |
| mixed-batch | 2−2ε | 13.26 | 12.95 | 31.67 | 9.3 | 9.3 | 12.7 |

## Repeat run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 2.95 | 2.93 | 2.16 | 4.0 | 4.0 | 3.6 |
| contracted | 2−2ε | 3.20 | 3.10 | 2.24 | 4.0 | 4.0 | 3.8 |
| slashes-4 | D | 2.93 | 2.88 | 2.16 | 4.0 | 4.0 | 3.6 |
| slashes-6 | D | 2.90 | 3.03 | 2.09 | 4.1 | 4.1 | 3.6 |
| slashes-8 | D | 3.08 | 3.13 | 2.22 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 3.28 | 3.28 | 2.53 | 4.5 | 4.6 | 3.7 |
| slashes-12 | D | 6.64 | 6.09 | 5.82 | 7.0 | 7.2 | 5.6 |
| vector-polarization | D | 2.98 | 2.94 | 2.31 | 4.0 | 4.1 | 3.6 |
| axial-polarization | D | 3.07 | 2.96 | 2.18 | 4.0 | 4.1 | 3.6 |
| axial-polarization-HV | D | 3.36 | 3.19 | 2.90 | 4.2 | 4.2 | 3.8 |
| odd-gamma5-HV | D | 3.20 | 3.27 | 2.38 | 4.0 | 4.0 | 3.8 |
| odd-gamma5-HV-D | D | 3.14 | 3.15 | 2.26 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 3.23 | 3.21 | 2.34 | 4.1 | 4.1 | 3.7 |
| mixed-batch | D | 13.72 | 13.48 | 25.66 | 9.8 | 9.8 | 10.5 |
| mixed-batch | 2−2ε | 12.75 | 12.84 | 31.59 | 9.3 | 9.3 | 12.7 |

## Fresh-process overview

Medians across 36 three-engine blocks per workload. Each consecutive six blocks used all six engine orders in shuffled order after an initial warmup. Each Spinach process used the same driver executable with the selected release library. The driver checked the actual library path and each build’s exact difference against FORM before timing. Peak RSS here is the median of the individual processes’ peak RSS.

| Workload | Before wall (ms) | After wall (ms) | FORM wall (ms) | Before CPU (ms) | After CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | After RSS (MiB) | FORM RSS (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 8,192 terms, symbolic D | 16.33 | 16.28 | 28.85 | 14.87 | 14.76 | 27.19 | 9.70 | 9.75 | 10.45 |
| 8,192 terms, D = 2−2ε | 14.91 | 15.02 | 34.17 | 13.51 | 13.64 | 32.27 | 9.25 | 9.28 | 12.62 |
| Single 12-slash trace, symbolic D | 8.22 | 7.50 | 7.30 | 6.99 | 6.26 | 5.89 | 7.05 | 7.16 | 5.59 |

[Individual paired measurements](dirac-form-final-sum-paired-m3.csv)

### Paired savings from optimizing final sum construction

Each value is the median of the within-block differences (previous Spinach minus new Spinach). The 95% intervals use order statistics, treating the 36 blocks as independent. They describe repeat measurements on this machine and fixture.

| Workload | CPU saving (ms) | Wall saving (ms) | Peak RSS saving (MiB) |
| --- | ---: | ---: | ---: |
| Single 12-slash trace | 0.81 (0.60 to 1.00) | 0.83 (0.54 to 1.05) | -0.11 (-0.11 to -0.09) |
| 8,192 terms, symbolic D | 0.01 (-0.22 to 0.15) | 0.03 (-0.29 to 0.19) | -0.04 (-0.08 to -0.02) |
| 8,192 terms, D = 2−2ε | -0.05 (-0.19 to 0.13) | -0.07 (-0.21 to 0.20) | -0.05 (-0.06 to -0.03) |

For the single trace, the difference between the process CPU medians narrowed from 1.0995 to 0.3680 ms, closing 66.5% of the gap measured in these runs. The new Spinach build used less CPU than the old build in 34 of 36 blocks. FORM still used less CPU than new Spinach in 31 of 36. The median paired increase in Spinach peak RSS was 0.109 MiB. On both mixed batches, the intervals for the Spinach CPU change included zero, and Spinach used less CPU and peak memory than FORM in every block.
