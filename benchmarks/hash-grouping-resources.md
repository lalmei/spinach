# CPU time and peak memory for the gamma-word grouping benchmark

Apple M3 release builds compared with serial FORM 5.0.2. “Before” is Spinach commit `de8faa4`. CPU time is median child user plus system time in milliseconds over five interleaved runs after a warmup. Memory is the maximum peak resident set size (RSS) in MiB among those five runs. The measurements include process startup, input parsing, algebra, and final collection. The [CSV](dirac-form-hash-grouping-m3.csv) also records wall time. Each fixture passed the exact symbolic comparison with FORM before timing.

## First run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 3.90 | 3.56 | 3.03 | 4.0 | 4.0 | 3.6 |
| contracted | 2−2ε | 3.90 | 3.70 | 2.85 | 4.1 | 4.0 | 3.8 |
| slashes-4 | D | 3.87 | 3.77 | 2.78 | 4.0 | 4.0 | 3.6 |
| slashes-6 | D | 4.23 | 3.91 | 2.74 | 4.1 | 4.1 | 3.6 |
| slashes-8 | D | 4.10 | 4.11 | 2.92 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 4.37 | 4.56 | 3.31 | 4.5 | 4.4 | 3.7 |
| slashes-12 | D | 12.01 | 11.64 | 7.28 | 7.0 | 7.0 | 5.6 |
| vector-polarization | D | 5.24 | 6.10 | 3.69 | 4.1 | 4.1 | 3.6 |
| axial-polarization | D | 5.00 | 4.61 | 4.09 | 4.1 | 4.1 | 3.6 |
| axial-polarization-HV | D | 4.66 | 4.94 | 4.27 | 4.2 | 4.2 | 3.9 |
| odd-gamma5-HV | D | 4.06 | 4.13 | 3.22 | 4.0 | 4.0 | 3.8 |
| odd-gamma5-HV-D | D | 4.43 | 4.95 | 3.69 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 5.66 | 5.11 | 4.17 | 4.1 | 4.1 | 3.8 |
| mixed-batch | D | 22.57 | 17.72 | 34.87 | 10.0 | 9.7 | 11.0 |
| mixed-batch | 2−2ε | 25.78 | 18.44 | 40.52 | 9.4 | 9.3 | 12.8 |

## Repeat run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 3.70 | 3.89 | 2.87 | 4.0 | 4.0 | 3.6 |
| contracted | 2−2ε | 4.21 | 3.88 | 3.10 | 4.0 | 4.0 | 3.8 |
| slashes-4 | D | 3.96 | 3.73 | 2.98 | 4.0 | 4.0 | 3.6 |
| slashes-6 | D | 6.63 | 6.25 | 4.76 | 4.1 | 4.1 | 3.6 |
| slashes-8 | D | 4.83 | 5.32 | 3.68 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 6.82 | 7.50 | 5.57 | 4.5 | 4.4 | 3.8 |
| slashes-12 | D | 20.25 | 20.98 | 12.46 | 7.0 | 7.0 | 5.7 |
| vector-polarization | D | 8.37 | 9.07 | 6.39 | 4.1 | 4.1 | 3.7 |
| axial-polarization | D | 7.90 | 9.10 | 6.80 | 4.1 | 4.1 | 3.7 |
| axial-polarization-HV | D | 7.96 | 7.78 | 6.70 | 4.2 | 4.2 | 3.9 |
| odd-gamma5-HV | D | 7.67 | 7.61 | 4.96 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-D | D | 8.18 | 7.14 | 6.97 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 6.32 | 6.63 | 5.77 | 4.1 | 4.1 | 3.8 |
| mixed-batch | D | 31.13 | 27.64 | 38.84 | 9.9 | 9.7 | 10.9 |
| mixed-batch | 2−2ε | 30.26 | 23.31 | 49.08 | 9.4 | 9.3 | 13.1 |

## Balanced paired comparison

The same Spinach driver loaded each release library in turn. The dynamic loader confirmed the library path and FORM verified each result before measurement. Each workload had one warmup per engine followed by 36 blocks of three fresh processes. Each consecutive set of six blocks used all six possible engine orders in shuffled order. The inputs and machine were fixed. The intervals below describe repeat timing on that fixture and host, treating blocks as independent. They do not measure variability across physical amplitudes, platforms or FORM configurations.

| Median paired saving for hash-grouped Spinach | CPU, ms (95% median interval) | Wall, ms (95% median interval) | Peak RSS, MiB (95% median interval) |
| --- | ---: | ---: | ---: |
| Symbolic-D batch vs previous Spinach | 5.58 (4.83 to 6.69) | 5.33 (3.99 to 7.19) | −0.031 (−0.047 to 0.000) |
| Symbolic-D batch vs FORM | 12.47 (12.17 to 13.39) | 13.01 (12.58 to 13.74) | 0.727 (0.688 to 0.797) |
| 12 slashes vs previous Spinach | 0.05 (−0.15 to 0.15) | 0.04 (−0.22 to 0.23) | 0.016 (0.000 to 0.031) |
| 12 slashes vs FORM | −4.30 (−4.45 to −4.18) | −4.15 (−4.36 to −4.00) | −1.203 (−1.219 to −1.203) |

Positive savings mean the candidate used fewer resources. The intervals use order statistics of the 36 within-block differences. On the batch, Spinach beat FORM in CPU and peak RSS in 36/36 blocks and in wall time in 35/36. On 12 slashes, FORM won CPU and peak RSS in 36/36 and wall time in 35/36. The two five-sample suites also favored FORM on CPU and memory on all of the small trace and polarization fixtures. These are end-to-end measurements with each engine reading its native input format. [Individual paired samples](dirac-form-hash-grouping-paired-m3.csv)
