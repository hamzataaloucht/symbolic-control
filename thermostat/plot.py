"""Plots of the building runs. Reads every output/building_<threads>threads.csv written by ./thermo building."""

import csv
import glob

import matplotlib.pyplot as plt


def load_runs():
    runs = {}
    for filename in sorted(glob.glob("output/building_*threads.csv")):
        rows = list(csv.DictReader(open(filename)))
        if rows:
            runs[int(rows[0]["threads"])] = rows
    return dict(sorted(runs.items()))


def seconds_label(s):
    if s < 0.001:
        return "<1 ms"
    if s < 1:
        return f"{s * 1000:.0f} ms"
    if s < 120:
        return f"{s:.1f} s"
    return f"{s / 60:.1f} min"


def plot_time(runs):
    fig, ax = plt.subplots(figsize=(9, 5))
    width = 0.8 / len(runs)
    for k, (threads, rows) in enumerate(runs.items()):
        N = [int(r["N"]) + (k - (len(runs) - 1) / 2) * width for r in rows]
        total = [float(r["total_s"]) for r in rows]
        bars = ax.bar(N, total, width, label=f"{threads} thread" + ("" if threads == 1 else "s"))
        for bar, t in zip(bars, total):
            ax.annotate(seconds_label(t), (bar.get_x() + bar.get_width() / 2, t),
                        ha="center", va="bottom", fontsize=8)
    ax.set_yscale("log")
    ax.set_xlabel("number of rooms N")
    ax.set_ylabel("total time (log scale)")
    ax.set_title("Total time: abstraction + winning domain + maximal controller")
    ax.legend()
    fig.tight_layout()
    fig.savefig("output/time.png", dpi=150)


def plot_memory(runs):
    rows = runs[max(runs)]
    N = [int(r["N"]) for r in rows]
    peak_mb = [float(r["peak_GB"]) * 1000 for r in rows]

    fig, ax = plt.subplots(figsize=(9, 5))
    bars = ax.bar(N, peak_mb, color="tab:orange")
    for bar, m in zip(bars, peak_mb):
        label = f"{m:.0f} MB" if m < 1000 else f"{m / 1000:.1f} GB"
        ax.annotate(label, (bar.get_x() + bar.get_width() / 2, m), ha="center", va="bottom", fontsize=8)
    ax.set_yscale("log")
    ax.set_xlabel("number of rooms N")
    ax.set_ylabel("peak memory (log scale)")
    ax.set_title("Peak memory measured during the run")
    fig.tight_layout()
    fig.savefig("output/memory.png", dpi=150)


runs = load_runs()
if not runs:
    print("No output/building_*threads.csv found: run ./thermo building first.")
else:
    plot_time(runs)
    plot_memory(runs)
    print("Saved output/time.png and output/memory.png")
