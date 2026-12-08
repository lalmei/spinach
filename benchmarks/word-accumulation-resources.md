# CPU time and peak memory for the word accumulation benchmark

Apple M3 release builds compared with serial FORM 5.0.2. “Before” is Spinach commit `28de7e3`. CPU time is median child user plus system time in milliseconds over five interleaved runs after a warmup. Memory is the maximum peak resident set size (RSS) in MiB among those five runs. The measurements include process startup, input parsing, algebra, and final collection. The [CSV](dirac-form-word-accumulation-m3.csv) also records wall time. Each fixture passed the exact symbolic comparison with FORM before timing.

## First run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 6.38 | 7.96 | 6.37 | 4.1 | 4.0 | 3.7 |
| contracted | 2−2ε | 7.15 | 8.21 | 5.92 | 4.1 | 4.1 | 3.8 |
| slashes-4 | D | 7.29 | 7.37 | 6.21 | 4.1 | 4.1 | 3.6 |
| slashes-6 | D | 7.44 | 7.00 | 5.90 | 4.1 | 4.0 | 3.7 |
| slashes-8 | D | 7.90 | 6.72 | 6.43 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 8.75 | 8.30 | 5.81 | 4.5 | 4.4 | 3.8 |
| slashes-12 | D | 17.75 | 17.83 | 12.85 | 7.0 | 7.0 | 5.7 |
| vector-polarization | D | 7.85 | 7.45 | 6.03 | 4.1 | 4.1 | 3.6 |
| axial-polarization | D | 7.51 | 8.16 | 5.79 | 4.1 | 4.1 | 3.7 |
| axial-polarization-HV | D | 7.00 | 7.44 | 7.27 | 4.2 | 4.2 | 3.9 |
| odd-gamma5-HV | D | 7.23 | 7.42 | 5.97 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-D | D | 6.96 | 8.02 | 5.11 | 4.1 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 6.87 | 6.04 | 4.97 | 4.1 | 4.1 | 3.8 |
| mixed-batch | D | 38.03 | 34.79 | 41.60 | 9.9 | 9.8 | 11.1 |
| mixed-batch | 2−2ε | 40.45 | 36.47 | 55.86 | 9.4 | 9.3 | 13.2 |

## Repeat run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 6.78 | 6.47 | 5.63 | 4.1 | 4.0 | 3.6 |
| contracted | 2−2ε | 6.07 | 6.35 | 5.05 | 4.1 | 4.1 | 3.8 |
| slashes-4 | D | 7.32 | 7.54 | 4.87 | 4.1 | 4.1 | 3.6 |
| slashes-6 | D | 6.56 | 6.13 | 5.08 | 4.1 | 4.1 | 3.7 |
| slashes-8 | D | 6.47 | 7.26 | 5.42 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 7.48 | 7.83 | 5.11 | 4.4 | 4.4 | 3.8 |
| slashes-12 | D | 18.39 | 16.64 | 11.29 | 7.0 | 7.0 | 5.6 |
| vector-polarization | D | 6.62 | 6.72 | 4.73 | 4.1 | 4.1 | 3.6 |
| axial-polarization | D | 7.20 | 7.03 | 4.97 | 4.1 | 4.0 | 3.6 |
| axial-polarization-HV | D | 7.17 | 7.73 | 6.62 | 4.2 | 4.2 | 3.9 |
| odd-gamma5-HV | D | 6.18 | 6.39 | 5.88 | 4.0 | 4.0 | 3.8 |
| odd-gamma5-HV-D | D | 7.39 | 6.80 | 4.76 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 6.40 | 7.42 | 5.50 | 4.1 | 4.1 | 3.8 |
| mixed-batch | D | 39.47 | 34.06 | 43.32 | 9.9 | 9.8 | 10.9 |
| mixed-batch | 2−2ε | 40.20 | 32.87 | 53.37 | 9.5 | 9.4 | 12.9 |
