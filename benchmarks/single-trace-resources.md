# CPU time and peak memory for the single-trace benchmark

Apple M3 release builds compared with serial FORM 5.0.2. “Before” is Spinach commit `7975882`. CPU time is median child user plus system time in milliseconds over five interleaved runs after a warmup. Memory is the maximum peak resident set size (RSS) in MiB among those five runs. The measurements include process startup, input parsing, algebra, and final collection. The [CSV](dirac-form-single-trace-m3.csv) also records wall time. Each fixture passed the exact symbolic comparison with FORM before timing.

## First run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 4.21 | 4.66 | 3.61 | 4.0 | 4.0 | 3.6 |
| contracted | 2−2ε | 3.28 | 3.74 | 2.77 | 4.0 | 4.0 | 3.8 |
| slashes-4 | D | 3.36 | 3.04 | 2.28 | 4.0 | 4.0 | 3.6 |
| slashes-6 | D | 3.09 | 3.18 | 2.38 | 4.1 | 4.0 | 3.6 |
| slashes-8 | D | 3.13 | 3.21 | 2.46 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 3.62 | 3.43 | 2.43 | 4.4 | 4.5 | 3.7 |
| slashes-12 | D | 9.27 | 7.97 | 6.66 | 6.8 | 7.1 | 5.6 |
| vector-polarization | D | 3.10 | 3.12 | 2.26 | 4.1 | 4.1 | 3.6 |
| axial-polarization | D | 3.10 | 3.43 | 2.26 | 4.1 | 4.1 | 3.6 |
| axial-polarization-HV | D | 3.21 | 3.58 | 3.10 | 4.2 | 4.2 | 3.9 |
| odd-gamma5-HV | D | 3.21 | 3.50 | 2.58 | 4.0 | 4.0 | 3.8 |
| odd-gamma5-HV-D | D | 3.01 | 3.09 | 2.36 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 3.52 | 3.38 | 2.64 | 4.0 | 4.0 | 3.7 |
| mixed-batch | D | 14.74 | 14.94 | 27.02 | 9.8 | 9.7 | 10.7 |
| mixed-batch | 2−2ε | 13.26 | 13.43 | 32.58 | 9.3 | 9.3 | 12.7 |

## Repeat run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 3.52 | 3.03 | 2.36 | 4.0 | 4.0 | 3.6 |
| contracted | 2−2ε | 3.50 | 3.29 | 2.59 | 4.0 | 4.0 | 3.8 |
| slashes-4 | D | 3.51 | 2.98 | 2.45 | 4.0 | 4.0 | 3.6 |
| slashes-6 | D | 3.34 | 3.04 | 2.52 | 4.0 | 4.0 | 3.6 |
| slashes-8 | D | 3.26 | 3.08 | 2.28 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 3.63 | 3.55 | 2.71 | 4.4 | 4.5 | 3.7 |
| slashes-12 | D | 8.53 | 7.50 | 6.16 | 6.8 | 7.0 | 5.6 |
| vector-polarization | D | 3.28 | 3.48 | 2.52 | 4.1 | 4.1 | 3.6 |
| axial-polarization | D | 3.96 | 3.47 | 2.37 | 4.1 | 4.0 | 3.6 |
| axial-polarization-HV | D | 3.74 | 3.39 | 3.01 | 4.2 | 4.2 | 3.8 |
| odd-gamma5-HV | D | 3.29 | 3.20 | 2.60 | 4.0 | 4.0 | 3.8 |
| odd-gamma5-HV-D | D | 3.24 | 3.34 | 2.54 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 3.60 | 3.76 | 2.48 | 4.1 | 4.1 | 3.7 |
| mixed-batch | D | 14.67 | 14.72 | 27.26 | 9.8 | 9.8 | 10.6 |
| mixed-batch | 2−2ε | 13.59 | 13.56 | 32.64 | 9.4 | 9.3 | 12.7 |

## Fresh-process overview

Medians across 36 three-engine blocks per workload. Each consecutive six blocks used all six engine orders in shuffled order after an initial warmup. Each Spinach process used the same driver executable with the selected release library. The driver checked the actual library path and each build’s exact difference against FORM before timing. Peak RSS here is the median of the individual processes’ peak RSS.

| Workload | Before wall (ms) | After wall (ms) | FORM wall (ms) | Before CPU (ms) | After CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | After RSS (MiB) | FORM RSS (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 8,192 terms, symbolic D | 15.97 | 16.13 | 28.38 | 14.58 | 14.63 | 26.63 | 9.69 | 9.70 | 10.44 |
| 8,192 terms, D = 2−2ε | 14.84 | 14.96 | 33.97 | 13.43 | 13.48 | 32.25 | 9.23 | 9.25 | 12.62 |
| Single 12-slash trace, symbolic D | 10.39 | 9.16 | 8.15 | 9.02 | 7.76 | 6.45 | 6.78 | 7.05 | 5.59 |

[Individual paired measurements](dirac-form-single-trace-paired-m3.csv)

### Paired savings from reusing partial products

Each value is the median of the within-block differences (previous Spinach minus new Spinach). The 95% intervals use order statistics, treating the 36 blocks as independent. They describe repeat measurements on this machine and fixture.

| Workload | CPU saving (ms) | Wall saving (ms) | Peak RSS saving (MiB) |
| --- | ---: | ---: | ---: |
| Single 12-slash trace | 1.15 (0.97 to 1.40) | 1.25 (0.90 to 1.47) | -0.27 (-0.28 to -0.25) |
| 8,192 terms, symbolic D | -0.09 (-0.21 to 0.18) | -0.09 (-0.34 to 0.20) | -0.02 (-0.03 to 0.00) |
| 8,192 terms, D = 2−2ε | -0.24 (-0.40 to 0.05) | -0.20 (-0.38 to -0.01) | -0.02 (-0.03 to 0.02) |
