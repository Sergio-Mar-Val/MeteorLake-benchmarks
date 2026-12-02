# Meteor Lake Microbenchmark Suite

C11 microbenchmark suite + Windows Python runner to evaluate **P-cores (Redwood Cove)**, **E-cores (Crestmont, Compute Tile)**, and **LP-E cores (Crestmont, SoC Tile)** on Intel Meteor Lake (e.g., Core Ultra 9 185H).

## Benchmarks (`src/`)
- `bench_int_alu.c`: Serial integer ALU dependency chain (latency/clock) and 8-way independent ILP (throughput).
- `bench_fp_fma.c`: Vectorizable FP64 FMA throughput (`-O2 -march=native`).
- `bench_branch.c`: Predictable vs. unpredictable branch performance (uses `noinline` helpers to prevent `cmov` conversion).
- `bench_cache_bw.c`: Pointer-chasing latency & sequential read bandwidth across L1D (16 KB, 40 KB), L2 (512 KB), L3 (8 MB — present on P/E, **absent on LP-E**), and DRAM (64 MB).

## Build (Windows, GCC/MinGW)
```bat
build.bat
```
Compiles all kernels with `-O2 -march=native -std=c11` into `bin\`.

## Run
```bat
python run_benchmarks.py --cores P-Core:0,E-Core:12,LP-E-Core:20 --runs 3 --csv results.csv
```
All Windows-specific core pinning (`SetProcessAffinityMask` via `ctypes`) is handled in `run_benchmarks.py`.


(This microbenchmark suite was created using an LLM)
