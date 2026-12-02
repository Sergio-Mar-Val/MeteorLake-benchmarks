#!/usr/bin/env python3
"""
Windows-friendly microbenchmark runner for Intel Meteor Lake (P / E / LP-E cores).
All OS-specific core pinning is handled here so the C kernels remain pure C11.
"""

import argparse
import csv
import ctypes
import os
import subprocess
import sys
from pathlib import Path

# Default logical CPU mapping for Intel Core Ultra 9 185H (6P+SMT=12, 8E=8, 2LP-E=2 -> 22 logical CPUs)
# Adjust via --cores if your OS enumerates cores differently.
DEFAULT_CORES = [
    ("P-Core", 0),
    ("E-Core", 12),
    ("LP-E-Core", 20),
]

BENCHMARKS = [
    ("int_alu_lat", "bench_int_alu", ["300000000", "latency"]),
    ("int_alu_tput", "bench_int_alu", ["800000000", "throughput"]),
    ("fp_fma", "bench_fp_fma", ["400000000", "1024"]),
    ("branch_pred", "bench_branch", ["100000000", "predictable"]),
    ("branch_unpred", "bench_branch", ["50000000", "unpredictable"]),
    ("mem_lat_16KB_L1", "bench_cache_bw", ["16", "latency", "50000000"]),
    ("mem_lat_40KB_L1_P_vs_E", "bench_cache_bw", ["40", "latency", "50000000"]),
    ("mem_lat_512KB_L2", "bench_cache_bw", ["512", "latency", "30000000"]),
    ("mem_lat_8MB_L3_vs_NoL3", "bench_cache_bw", ["8192", "latency", "10000000"]),
    ("mem_lat_64MB_DRAM", "bench_cache_bw", ["65536", "latency", "5000000"]),
    ("mem_bw_512KB_L2", "bench_cache_bw", ["512", "bandwidth", "200000000"]),
    ("mem_bw_8MB_L3_vs_NoL3", "bench_cache_bw", ["8192", "bandwidth", "200000000"]),
    ("mem_bw_64MB_DRAM", "bench_cache_bw", ["65536", "bandwidth", "200000000"]),
]


def pin_process(proc: subprocess.Popen, core_id: int) -> None:
    """Pin a running subprocess to a single logical CPU core."""
    if sys.platform == "win32":
        mask = ctypes.c_size_t(1 << core_id)
        kernel32 = ctypes.windll.kernel32
        ok = kernel32.SetProcessAffinityMask(ctypes.c_void_p(proc._handle), mask)
        if not ok:
            err = ctypes.GetLastError()
            raise OSError(f"SetProcessAffinityMask failed for core {core_id} (WinError {err})")
    else:
        os.sched_setaffinity(proc.pid, {core_id})


def run_one(exe_path: Path, args: list[str], core_id: int) -> dict:
    proc = subprocess.Popen(
        [str(exe_path), *args],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )
    pin_process(proc, core_id)
    stdout, stderr = proc.communicate()
    if proc.returncode != 0:
        raise RuntimeError(f"{exe_path.name} failed (exit {proc.returncode}): {stderr.strip()}")

    for line in stdout.splitlines():
        if line.startswith("RESULT,"):
            parts = line.strip().split(",")
            return {
                "metric": parts[1],
                "value": float(parts[2]),
                "unit": parts[3],
                "elapsed_s": float(parts[4]),
            }
    raise RuntimeError(f"No RESULT line in output of {exe_path.name}: {stdout!r}")


def parse_cores(spec: str) -> list[tuple[str, int]]:
    pairs = []
    for item in spec.split(","):
        label, cid = item.split(":")
        pairs.append((label.strip(), int(cid.strip())))
    return pairs


def main() -> None:
    parser = argparse.ArgumentParser(description="Run Meteor Lake C microbenchmarks pinned per core type.")
    parser.add_argument("--bin-dir", default="bin", help="Directory containing compiled .exe binaries")
    parser.add_argument("--cores", default=None, help="Comma-separated Label:CoreID pairs, e.g. P-Core:0,E-Core:12,LP-E-Core:20")
    parser.add_argument("--runs", type=int, default=3, help="Number of repetitions per benchmark (median reported)")
    parser.add_argument("--csv", default="results.csv", help="Output CSV path")
    args = parser.parse_args()

    bin_dir = Path(args.bin_dir)
    cores = parse_cores(args.cores) if args.cores else DEFAULT_CORES
    ext = ".exe" if sys.platform == "win32" else ""

    rows = []
    print(f"{'Benchmark':<26} {'Core Type':<12} {'Core':>4} {'Median':>12} {'Unit':<10}")
    print("-" * 70)

    for bench_name, bin_name, bench_args in BENCHMARKS:
        exe = bin_dir / f"{bin_name}{ext}"
        if not exe.exists():
            print(f"[SKIP] Missing binary: {exe}", file=sys.stderr)
            continue

        for label, core_id in cores:
            samples = []
            unit = ""
            for _ in range(args.runs):
                res = run_one(exe, bench_args, core_id)
                samples.append(res["value"])
                unit = res["unit"]
            samples.sort()
            median = samples[len(samples) // 2]
            print(f"{bench_name:<26} {label:<12} {core_id:>4} {median:>12.4f} {unit:<10}")
            rows.append({
                "benchmark": bench_name,
                "core_type": label,
                "core_id": core_id,
                "median": median,
                "unit": unit,
                "runs": args.runs,
            })

    if rows:
        with open(args.csv, "w", newline="") as f:
            writer = csv.DictWriter(f, fieldnames=["benchmark", "core_type", "core_id", "median", "unit", "runs"])
            writer.writeheader()
            writer.writerows(rows)
        print(f"\nSaved {len(rows)} results to {args.csv}")


if __name__ == "__main__":
    main()
