# CPU time and peak memory for the generator-label lookup benchmark

Apple M3 release builds compared with serial FORM 5.0.2. “Before” is the pre-change reducer (`6e5a0b2` in the integrated history, originally `0df80dc`). CPU time is median child user plus system time in milliseconds over five interleaved runs after a warmup. Memory is the maximum peak resident set size (RSS) in MiB among those five runs. The measurements include process startup, input parsing, algebra, and final collection. The [CSV](dirac-form-generator-lookup-m3.csv) also records wall time. Each fixture passed the exact symbolic comparison with FORM before timing.

## First run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 4.69 | 4.72 | 3.34 | 4.0 | 4.0 | 3.7 |
| contracted | 2−2ε | 4.35 | 4.09 | 2.86 | 4.0 | 4.0 | 3.8 |
| slashes-4 | D | 3.52 | 3.63 | 3.23 | 4.0 | 4.0 | 3.6 |
| slashes-6 | D | 3.54 | 3.46 | 2.66 | 4.1 | 4.1 | 3.6 |
| slashes-8 | D | 3.27 | 3.34 | 2.57 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 3.89 | 3.99 | 2.56 | 4.4 | 4.4 | 3.7 |
| slashes-12 | D | 10.45 | 10.58 | 6.39 | 6.8 | 6.8 | 5.6 |
| vector-polarization | D | 3.65 | 3.75 | 2.85 | 4.1 | 4.1 | 3.6 |
| axial-polarization | D | 3.47 | 3.43 | 2.64 | 4.1 | 4.1 | 3.6 |
| axial-polarization-HV | D | 3.75 | 3.67 | 3.18 | 4.2 | 4.2 | 3.9 |
| odd-gamma5-HV | D | 3.59 | 3.59 | 2.64 | 4.0 | 4.0 | 3.8 |
| odd-gamma5-HV-D | D | 3.67 | 3.47 | 2.67 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 3.67 | 3.47 | 2.64 | 4.0 | 4.1 | 3.7 |
| mixed-batch | D | 21.08 | 20.40 | 28.95 | 9.8 | 9.8 | 10.5 |
| mixed-batch | 2−2ε | 19.66 | 19.28 | 34.37 | 9.4 | 9.3 | 12.7 |

## Repeat run

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| contracted | D | 2.95 | 2.94 | 2.18 | 4.0 | 4.0 | 3.6 |
| contracted | 2−2ε | 3.00 | 2.96 | 2.20 | 4.0 | 4.0 | 3.8 |
| slashes-4 | D | 3.32 | 3.28 | 2.47 | 4.0 | 4.0 | 3.6 |
| slashes-6 | D | 3.07 | 3.15 | 2.24 | 4.0 | 4.1 | 3.6 |
| slashes-8 | D | 3.20 | 3.32 | 2.43 | 4.1 | 4.1 | 3.6 |
| slashes-10 | D | 3.71 | 3.71 | 2.52 | 4.4 | 4.4 | 3.7 |
| slashes-12 | D | 10.35 | 10.38 | 6.19 | 6.8 | 6.8 | 5.6 |
| vector-polarization | D | 3.39 | 3.13 | 2.34 | 4.0 | 4.1 | 3.6 |
| axial-polarization | D | 3.47 | 3.06 | 2.42 | 4.1 | 4.1 | 3.6 |
| axial-polarization-HV | D | 3.47 | 3.29 | 2.99 | 4.2 | 4.2 | 3.8 |
| odd-gamma5-HV | D | 3.24 | 3.08 | 2.30 | 4.0 | 4.0 | 3.8 |
| odd-gamma5-HV-D | D | 3.22 | 3.07 | 2.31 | 4.0 | 4.0 | 3.9 |
| odd-gamma5-HV-generic | D | 3.34 | 3.41 | 2.41 | 4.0 | 4.1 | 3.8 |
| mixed-batch | D | 19.48 | 22.34 | 27.42 | 9.8 | 9.8 | 10.8 |
| mixed-batch | 2−2ε | 19.33 | 17.95 | 32.48 | 9.3 | 9.4 | 12.7 |

## Focused batch check

Median CPU and maximum RSS over 31 interleaved samples per engine and dimension.

| Workload | Dimension | Before CPU (ms) | Spinach CPU (ms) | FORM CPU (ms) | Before RSS (MiB) | Spinach RSS (MiB) | FORM RSS (MiB) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| mixed-batch | D | 19.42 | 18.79 | 26.47 | 9.8 | 9.8 | 10.6 |
| mixed-batch | 2−2ε | 19.82 | 19.03 | 34.28 | 9.4 | 9.4 | 12.7 |
