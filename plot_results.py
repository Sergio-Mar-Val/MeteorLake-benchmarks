#!/usr/bin/env python3
"""
Generate comparison charts from results.csv produced by run_benchmarks.py.
Requires: matplotlib (pip install matplotlib)
"""

import argparse
import csv
from collections import defaultdict
from pathlib import Path

import matplotlib.pyplot as plt

COMPUTE_BENCHES = [
    ("int_alu_lat", "Int ALU Lat\n(Gops/s)"),
    ("int_alu_tput", "Int ALU Tput\n(Gops/s)"),
    ("fp_fma", "FP64 FMA\n(GFLOP/s)"),
    ("branch_pred", "Branch Pred\n(ns/branch)"),
    ("branch_unpred", "Branch Unpred\n(ns/branch)"),
]

MEM_LAT_BENCHES = [
    ("mem_lat_16KB_L1", "16 KB\n(L1D)"),
    ("mem_lat_40KB_L1_P_vs_E", "40 KB\n(P L1D / E L2)"),
    ("mem_lat_512KB_L2", "512 KB\n(L2)"),
    ("mem_lat_8MB_L3_vs_NoL3", "8 MB\n(L3 / No L3)"),
    ("mem_lat_64MB_DRAM", "64 MB\n(DRAM)"),
]

MEM_BW_BENCHES = [
    ("mem_bw_512KB_L2", "512 KB (L2)"),
    ("mem_bw_8MB_L3_vs_NoL3", "8 MB (L3 / No L3)"),
    ("mem_bw_64MB_DRAM", "64 MB (DRAM)"),
]

CORE_COLORS = {
    "P-Core": "#1f77b4",
    "E-Core": "#ff7f0e",
    "LP-E-Core": "#2ca02c",
}


def load_csv(path: Path):
    data = defaultdict(dict)
    core_order = []
    with open(path, newline="") as f:
        for row in csv.DictReader(f):
            ct = row["core_type"]
            if ct not in core_order:
                core_order.append(ct)
            data[row["benchmark"]][ct] = float(row["median"])
    return data, core_order


def plot_grouped(data, core_order, benches, title, ylabel, out_path: Path, log_y: bool = False):
    present = [(k, lbl) for k, lbl in benches if k in data]
    if not present:
        return

    n_groups = len(present)
    n_cores = len(core_order)
    width = 0.8 / max(n_cores, 1)

    fig, ax = plt.subplots(figsize=(max(7, n_groups * 1.6), 4.8))
    x = list(range(n_groups))

    for idx, ct in enumerate(core_order):
        vals = [data[k].get(ct, 0.0) for k, _ in present]
        offsets = [xi + (idx - (n_cores - 1) / 2) * width for xi in x]
        color = CORE_COLORS.get(ct, None)
        bars = ax.bar(offsets, vals, width=width, label=ct, color=color, edgecolor="black", linewidth=0.5)
        for bar, v in zip(bars, vals):
            if v > 0:
                ax.text(
                    bar.get_x() + bar.get_width() / 2,
                    v,
                    f"{v:.1f}",
                    ha="center",
                    va="bottom",
                    fontsize=7.5,
                )

    ax.set_xticks(x)
    ax.set_xticklabels([lbl for _, lbl in present])
    ax.set_ylabel(ylabel)
    ax.set_title(title)
    if log_y:
        ax.set_yscale("log")
    ax.grid(axis="y", linestyle="--", alpha=0.4)
    ax.legend()
    fig.tight_layout()
    fig.savefig(out_path, dpi=180)
    plt.close(fig)
    print(f"Saved {out_path}")


def main():
    parser = argparse.ArgumentParser(description="Plot Meteor Lake microbenchmark results.")
    parser.add_argument("--csv", default="results.csv", help="Input CSV from run_benchmarks.py")
    parser.add_argument("--out-dir", default="charts", help="Directory to save PNG charts")
    args = parser.parse_args()

    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    data, core_order = load_csv(Path(args.csv))

    plot_grouped(
        data, core_order, COMPUTE_BENCHES,
        "Compute & Branch Microbenchmarks (P vs E vs LP-E)",
        "Throughput (Gops/s, GFLOP/s) / Latency (ns/branch)",
        out_dir / "chart_compute.png",
    )
    plot_grouped(
        data, core_order, MEM_LAT_BENCHES,
        "Memory Hierarchy Pointer-Chasing Latency",
        "Latency (ns / access, log scale)",
        out_dir / "chart_memory_latency.png",
        log_y=True,
    )
    plot_grouped(
        data, core_order, MEM_BW_BENCHES,
        "Memory Hierarchy Sequential Read Bandwidth",
        "Bandwidth (GB/s)",
        out_dir / "chart_memory_bandwidth.png",
    )


if __name__ == "__main__":
    main()
