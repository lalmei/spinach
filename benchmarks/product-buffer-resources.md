# CPU time and peak memory for the product-buffer benchmark

Apple M3 release builds compared with serial FORM 5.0.2. “Before” is Spinach commit `cda27dd`. CPU time is median child user plus system time in milliseconds over five interleaved runs after a warmup. Memory is the maximum peak resident set size (RSS) in MiB among those five runs. The measurements include process startup, input parsing, algebra, and final collection. The [CSV](dirac-form-insertion-m3.csv) also records wall time. Each fixture passed the exact symbolic comparison with FORM before timing.

## First run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 3.66 | 3.77 | 2.62 | 4.0 | 4.0 | 3.6 |
| contracted | 2−2ε | 3.42 | 3.60 | 2.77 | 4.0 | 4.0 | 3.8 |
| slashes-4 | D | 3.47 | 3.39 | 2.44 | 4.0 | 4.0 | 3.6 |
| slashes-6 | D | 3.30 | 3.27 | 2.22 | 4.1 | 4.0 | 3.6 |
| slashes-8 | D | 3.07 | 3.08 | 2.34 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 3.84 | 3.56 | 2.51 | 4.4 | 4.4 | 3.7 |
| slashes-12 | D | 10.38 | 10.21 | 6.18 | 6.8 | 6.8 | 5.6 |
| vector-polarization | D | 3.22 | 3.29 | 2.46 | 4.1 | 4.0 | 3.6 |
| axial-polarization | D | 3.39 | 3.29 | 2.54 | 4.1 | 4.0 | 3.6 |
| axial-polarization-HV | D | 3.50 | 3.77 | 3.13 | 4.2 | 4.2 | 3.8 |
| odd-gamma5-HV | D | 3.30 | 3.24 | 2.51 | 4.0 | 4.0 | 3.8 |
| odd-gamma5-HV-D | D | 3.19 | 3.08 | 2.40 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 3.06 | 3.20 | 2.30 | 4.1 | 4.0 | 3.7 |
| mixed-batch | D | 43.48 | 38.80 | 28.59 | 12.1 | 11.9 | 10.5 |
| mixed-batch | 2−2ε | 47.95 | 41.00 | 32.27 | 13.0 | 12.7 | 12.7 |

## Repeat run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 3.27 | 3.11 | 2.23 | 4.0 | 4.0 | 3.6 |
| contracted | 2−2ε | 3.22 | 3.11 | 2.19 | 4.0 | 4.0 | 3.8 |
| slashes-4 | D | 3.09 | 2.91 | 2.22 | 4.0 | 4.0 | 3.6 |
| slashes-6 | D | 2.92 | 3.07 | 2.17 | 4.0 | 4.0 | 3.6 |
| slashes-8 | D | 3.21 | 3.07 | 2.21 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 3.69 | 3.51 | 2.56 | 4.4 | 4.3 | 3.7 |
| slashes-12 | D | 10.08 | 10.36 | 6.06 | 6.8 | 6.8 | 5.6 |
| vector-polarization | D | 3.15 | 3.15 | 2.25 | 4.0 | 4.0 | 3.6 |
| axial-polarization | D | 3.24 | 3.11 | 2.38 | 4.0 | 4.0 | 3.6 |
| axial-polarization-HV | D | 3.35 | 3.41 | 2.92 | 4.2 | 4.2 | 3.9 |
| odd-gamma5-HV | D | 2.94 | 2.99 | 2.29 | 4.0 | 4.0 | 3.8 |
| odd-gamma5-HV-D | D | 3.49 | 3.66 | 2.88 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 3.36 | 3.19 | 2.32 | 4.1 | 4.0 | 3.7 |
| mixed-batch | D | 42.11 | 35.90 | 26.36 | 12.2 | 11.9 | 10.5 |
| mixed-batch | 2−2ε | 47.58 | 41.61 | 32.18 | 13.0 | 12.8 | 12.6 |
