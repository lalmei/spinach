# CPU time and peak memory for the GiNaC conversion benchmark

Apple M3 release builds compared with serial FORM 5.0.2. “Before” is Spinach commit `602a3e3`. CPU time is median child user plus system time in milliseconds over five interleaved runs after a warmup. Memory is the maximum peak resident set size (RSS) in MiB among those five runs. The measurements include process startup, input parsing, algebra, and final collection. The [CSV](dirac-form-finalize-m3.csv) also records wall time. Each fixture passed the exact symbolic comparison with FORM before timing.

## First run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 4.33 | 4.25 | 3.36 | 4.0 | 4.0 | 3.6 |
| contracted | 2−2ε | 3.97 | 4.07 | 2.86 | 4.0 | 4.0 | 3.8 |
| slashes-4 | D | 3.52 | 3.45 | 2.50 | 4.0 | 4.0 | 3.6 |
| slashes-6 | D | 3.36 | 3.42 | 2.59 | 4.0 | 4.0 | 3.6 |
| slashes-8 | D | 3.59 | 3.25 | 2.75 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 4.46 | 4.58 | 2.88 | 4.4 | 4.4 | 3.7 |
| slashes-12 | D | 10.44 | 10.69 | 6.49 | 6.8 | 6.8 | 5.6 |
| vector-polarization | D | 4.89 | 4.37 | 3.25 | 4.1 | 4.1 | 3.6 |
| axial-polarization | D | 3.75 | 3.68 | 2.97 | 4.0 | 4.1 | 3.6 |
| axial-polarization-HV | D | 4.77 | 4.97 | 4.06 | 4.2 | 4.3 | 3.9 |
| odd-gamma5-HV | D | 3.90 | 4.26 | 3.08 | 4.0 | 4.0 | 3.8 |
| odd-gamma5-HV-D | D | 4.04 | 3.88 | 3.36 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 4.69 | 4.62 | 3.41 | 4.1 | 4.1 | 3.8 |
| mixed-batch | D | 41.23 | 36.43 | 28.73 | 11.9 | 10.2 | 10.5 |
| mixed-batch | 2−2ε | 47.16 | 34.76 | 34.60 | 12.8 | 9.8 | 12.9 |

## Repeat run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 6.51 | 5.47 | 5.04 | 4.0 | 4.0 | 3.7 |
| contracted | 2−2ε | 6.04 | 5.94 | 4.68 | 4.0 | 4.0 | 3.8 |
| slashes-4 | D | 4.08 | 4.43 | 3.39 | 4.0 | 4.0 | 3.6 |
| slashes-6 | D | 5.12 | 5.06 | 3.48 | 4.1 | 4.1 | 3.6 |
| slashes-8 | D | 4.10 | 4.43 | 3.52 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 3.94 | 4.29 | 2.78 | 4.4 | 4.4 | 3.7 |
| slashes-12 | D | 10.87 | 10.88 | 6.69 | 6.8 | 6.8 | 5.6 |
| vector-polarization | D | 3.68 | 3.32 | 2.58 | 4.0 | 4.0 | 3.6 |
| axial-polarization | D | 3.48 | 3.42 | 2.73 | 4.0 | 4.1 | 3.6 |
| axial-polarization-HV | D | 3.81 | 3.71 | 3.30 | 4.2 | 4.2 | 3.9 |
| odd-gamma5-HV | D | 3.30 | 3.36 | 2.57 | 4.0 | 4.0 | 3.8 |
| odd-gamma5-HV-D | D | 3.20 | 3.36 | 2.36 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 3.42 | 3.29 | 2.41 | 4.1 | 4.0 | 3.8 |
| mixed-batch | D | 37.23 | 32.90 | 27.18 | 11.9 | 10.2 | 10.5 |
| mixed-batch | 2−2ε | 43.89 | 32.53 | 32.96 | 12.8 | 9.8 | 12.7 |
