# Metal feasibility for generator-label lookup

The benchmark Mac exposed an Apple M3 integrated GPU with 10 cores and Metal 4. The [standalone probe](metal-label-lookup.mm) obtained a Metal device with unified memory, compiled and dispatched a compute kernel, and verified every returned generator ID against a CPU oracle using full string equality. The release reducer and the FORM benchmarks run on the CPU.

## One symbolic-D batch

Grouping the 8,192 input rows by their ordered words gives 4,943 words and 37,308 non-gamma-five generator occurrences across eight distinct tagged labels. The probe includes words whose summed coefficient vanishes, since the reducer reads their generators during validation. It assigns deterministic probe-local IDs. It measures lookup on this label stream, excluding parsing, grouping, dictionary construction, allocation and shader compilation. One thread resolves one tag. An exact four-byte encoding includes the index marker and distinguishes all tags in this fixture.

| Operation | Median wall time per batch |
| --- | ---: |
| CPU lookup on pre-parsed short labels, using the reducer’s two-byte key and 64-slot per-kind tables | 0.052 ms |
| Host packing from flattened fixture strings into a shared Metal buffer | 0.171 ms |
| CPU linear scan of the eight dictionary entries on packed input | 0.195 ms |
| GPU execution of the command buffer, from Metal timestamps | 0.018 ms |
| CPU encode, submit and wait, including GPU execution | 0.351 ms |
| Host packing plus encode, submit and wait | 0.522 ms |

The two CPU lookup paths reproduce the same IDs as Metal. The short-label path measures warmed, collision-free table hits on the eight fixture labels. Processing 31 timed batches after five warmups allows pipeline and buffer reuse. Each GPU batch consumes one command buffer, and every result is checked after the timed interval. The last row takes the median of the per-batch sums. The GPU timestamp interval lies inside the encode, submit and wait interval. [Apple command-buffer timing](https://developer.apple.com/documentation/metal/mtlcommandbuffer/gpustarttime)

Keeping generator lookup on the CPU saves about 0.47 ms per batch in this test. Even with the typed inputs already packed, waiting for the GPU result took about 0.35 ms. The reducer needs those IDs before it can traverse each word, so a standalone synchronous dispatch would add latency here. The probe excludes the cost of flattening separate word vectors and uses shared, preallocated buffers and a prebuilt dictionary on both paths.

A larger Metal experiment could keep the inputs resident and fuse several integer-only operations, such as preparing signed pairings for many equal-length words. Its comparison would need to cover the entire handoff back to GiNaC, check every resulting symbolic coefficient, and retain an exact path for rationals and coefficients that overflow fixed-width integers. These lookup measurements establish no speedup for that workload.

## Reproduction

From the repository root on a Mac with a Metal compute device and Xcode command-line tools:

```sh
work=$(mktemp -d)
python3 benchmarks/profile-batch.py "$work" --iterations 1
xcrun clang++ -std=c++17 -O3 -fobjc-arc -framework Foundation -framework Metal \
  benchmarks/metal-label-lookup.mm -o "$work/lookup"
"$work/lookup" "$work/batch"
```
