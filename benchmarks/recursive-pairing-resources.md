# CPU time and peak memory for the recursive pairing benchmark

Apple M3 release builds compared with serial FORM 5.0.2. “Before” is Spinach commit `e296007`. CPU time is median child user plus system time in milliseconds over five interleaved runs after a warmup. Memory is the maximum peak resident set size (RSS) in MiB among those five runs. The measurements include process startup, input parsing, algebra, and final collection. The [CSV](dirac-form-recursion-m3.csv) also records wall time. Each fixture passed the exact symbolic comparison with FORM before timing.

## First run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 7.62 | 6.40 | 4.83 | 4.0 | 4.0 | 3.7 |
| contracted | 2−2ε | 8.00 | 9.40 | 5.88 | 4.1 | 4.0 | 3.8 |
| slashes-4 | D | 8.21 | 5.97 | 5.90 | 4.0 | 4.1 | 3.6 |
| slashes-6 | D | 6.40 | 8.05 | 5.77 | 4.1 | 4.1 | 3.6 |
| slashes-8 | D | 8.11 | 6.42 | 4.80 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 7.38 | 7.29 | 7.08 | 4.4 | 4.4 | 3.8 |
| slashes-12 | D | 17.01 | 21.26 | 9.64 | 7.0 | 7.0 | 5.6 |
| vector-polarization | D | 6.29 | 6.42 | 5.25 | 4.1 | 4.1 | 3.6 |
| axial-polarization | D | 7.07 | 6.50 | 4.68 | 4.1 | 4.1 | 3.6 |
| axial-polarization-HV | D | 7.51 | 9.00 | 6.97 | 4.2 | 4.2 | 3.9 |
| odd-gamma5-HV | D | 6.21 | 6.62 | 5.63 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-D | D | 7.37 | 6.50 | 6.21 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 5.87 | 6.52 | 5.87 | 4.1 | 4.1 | 3.8 |
| mixed-batch | D | 54.64 | 42.16 | 41.68 | 10.2 | 10.1 | 11.0 |
| mixed-batch | 2−2ε | 59.63 | 39.08 | 51.19 | 9.9 | 9.5 | 13.5 |

## Repeat run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 6.53 | 7.10 | 5.12 | 4.0 | 4.0 | 3.7 |
| contracted | 2−2ε | 7.88 | 8.45 | 4.47 | 4.0 | 4.1 | 3.8 |
| slashes-4 | D | 6.27 | 8.53 | 5.45 | 4.0 | 4.1 | 3.6 |
| slashes-6 | D | 8.93 | 8.34 | 5.41 | 4.0 | 4.0 | 3.6 |
| slashes-8 | D | 6.19 | 5.94 | 5.63 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 8.92 | 7.93 | 5.54 | 4.4 | 4.5 | 3.7 |
| slashes-12 | D | 20.25 | 16.69 | 11.13 | 7.0 | 7.0 | 5.6 |
| vector-polarization | D | 8.42 | 8.15 | 4.99 | 4.1 | 4.1 | 3.7 |
| axial-polarization | D | 6.10 | 7.18 | 6.69 | 4.1 | 4.1 | 3.6 |
| axial-polarization-HV | D | 6.13 | 7.58 | 7.45 | 4.2 | 4.3 | 3.9 |
| odd-gamma5-HV | D | 5.25 | 7.34 | 4.90 | 4.0 | 4.0 | 3.8 |
| odd-gamma5-HV-D | D | 7.05 | 7.28 | 6.56 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 6.42 | 9.50 | 6.61 | 4.1 | 4.1 | 3.8 |
| mixed-batch | D | 58.21 | 44.29 | 46.97 | 10.2 | 10.0 | 10.5 |
| mixed-batch | 2−2ε | 56.50 | 42.60 | 53.38 | 9.9 | 9.5 | 13.1 |
