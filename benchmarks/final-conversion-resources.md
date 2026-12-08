# CPU time and peak memory for the final conversion benchmark

Apple M3 release builds compared with serial FORM 5.0.2. “Before” is Spinach commit `34adfd0`. CPU time is median child user plus system time in milliseconds over five interleaved runs after a warmup. Memory is the maximum peak resident set size (RSS) in MiB among those five runs. The measurements include process startup, input parsing, algebra, and final collection. The [CSV](dirac-form-conversion2-m3.csv) also records wall time. Each fixture passed the exact symbolic comparison with FORM before timing.

## First run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 8.68 | 8.21 | 6.23 | 4.1 | 4.0 | 3.6 |
| contracted | 2−2ε | 7.88 | 8.25 | 6.27 | 4.1 | 4.1 | 3.8 |
| slashes-4 | D | 6.24 | 6.27 | 4.90 | 4.1 | 4.1 | 3.6 |
| slashes-6 | D | 6.14 | 6.51 | 4.97 | 4.1 | 4.1 | 3.6 |
| slashes-8 | D | 6.24 | 6.23 | 4.43 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 6.57 | 7.29 | 5.29 | 4.4 | 4.4 | 3.8 |
| slashes-12 | D | 15.75 | 15.66 | 9.73 | 6.8 | 6.9 | 5.6 |
| vector-polarization | D | 6.86 | 6.74 | 5.65 | 4.1 | 4.1 | 3.6 |
| axial-polarization | D | 7.56 | 7.87 | 6.42 | 4.1 | 4.1 | 3.6 |
| axial-polarization-HV | D | 7.14 | 7.41 | 6.65 | 4.3 | 4.3 | 3.9 |
| odd-gamma5-HV | D | 7.43 | 6.58 | 5.38 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-D | D | 6.52 | 6.35 | 4.90 | 4.1 | 4.1 | 3.9 |
| odd-gamma5-HV-generic | D | 7.43 | 7.60 | 6.00 | 4.1 | 4.1 | 3.8 |
| mixed-batch | D | 37.98 | 35.47 | 38.68 | 10.1 | 9.8 | 11.2 |
| mixed-batch | 2−2ε | 32.32 | 31.49 | 44.66 | 9.4 | 9.3 | 12.7 |

## Repeat run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 4.52 | 4.30 | 3.35 | 4.0 | 4.1 | 3.6 |
| contracted | 2−2ε | 4.16 | 4.53 | 3.41 | 4.0 | 4.1 | 3.8 |
| slashes-4 | D | 4.17 | 4.49 | 3.52 | 4.0 | 4.0 | 3.6 |
| slashes-6 | D | 4.52 | 4.42 | 3.14 | 4.1 | 4.1 | 3.6 |
| slashes-8 | D | 4.37 | 4.41 | 3.22 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 5.28 | 5.47 | 3.53 | 4.4 | 4.4 | 3.8 |
| slashes-12 | D | 12.46 | 11.83 | 7.74 | 6.8 | 6.8 | 5.6 |
| vector-polarization | D | 4.42 | 4.77 | 3.57 | 4.1 | 4.1 | 3.6 |
| axial-polarization | D | 4.79 | 4.64 | 3.57 | 4.1 | 4.1 | 3.6 |
| axial-polarization-HV | D | 4.73 | 4.82 | 3.92 | 4.2 | 4.2 | 3.9 |
| odd-gamma5-HV | D | 4.76 | 4.51 | 4.44 | 4.0 | 4.0 | 3.8 |
| odd-gamma5-HV-D | D | 4.80 | 4.53 | 3.70 | 4.0 | 4.1 | 3.9 |
| odd-gamma5-HV-generic | D | 4.50 | 4.63 | 3.55 | 4.1 | 4.1 | 3.7 |
| mixed-batch | D | 32.10 | 28.88 | 32.40 | 10.1 | 9.8 | 10.5 |
| mixed-batch | 2−2ε | 27.66 | 26.33 | 38.16 | 9.4 | 9.4 | 12.7 |
