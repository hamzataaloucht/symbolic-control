import csv
import glob
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle

REGIONS = {
    "R1": (4.0, 5.0, 8.5, 9.5, "tab:blue"),
    "R2": (8.5, 9.5, 2.0, 3.0, "tab:blue"),
    "R3": (2.0, 3.0, 0.5, 1.5, "tab:green"),
    "R4": (3.0, 7.0, 3.0, 7.0, "tab:red"),
}


def read_run(filename):
    xs, ys = [], []
    with open(filename) as file:
        for row in csv.DictReader(file):
            xs.append(float(row["x1"]))
            ys.append(float(row["x2"]))
    return xs, ys


def draw_map(ax):
    for name, (x1min, x1max, x2min, x2max, color) in REGIONS.items():
        ax.add_patch(Rectangle((x1min, x2min), x1max - x1min, x2max - x2min, color=color, alpha=0.3))
        ax.text((x1min + x1max) / 2, (x2min + x2max) / 2, name, ha="center", va="center")
    ax.set_xlim(0, 10)
    ax.set_ylim(0, 10)
    ax.set_aspect("equal")
    ax.set_xlabel("x1")
    ax.set_ylabel("x2")


def main():
    fig, ax = plt.subplots(figsize=(6, 6))
    draw_map(ax)
    for k, color in [(0, "blue"), (1, "red")]:
        xs, ys = read_run(f"output/figure6_run{k}.csv")
        ax.plot(xs, ys, "-o", color=color, markersize=3)
        ax.plot(xs[0], ys[0], "ks")
    ax.set_title("Figure 6: starts (0.5, 4.5, 0) and (0.5, 4, 0)")
    fig.savefig("output/figure6.png", dpi=150)

    fig, ax = plt.subplots(figsize=(6, 6))
    draw_map(ax)
    for filename in sorted(glob.glob("output/figure7_run*.csv")):
        xs, ys = read_run(filename)
        ax.plot(xs, ys, "-", color="black", linewidth=0.7, alpha=0.6)
    ax.plot(6.8, 9.0, "ks")
    ax.set_title("Figure 7: 50 runs from (6.8, 9, 0)")
    fig.savefig("output/figure7.png", dpi=150)

    print("Saved output/figure6.png and output/figure7.png")
    plt.show()


if __name__ == "__main__":
    main()
