import csv
import math
import sys
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation
from plot import draw_map

MEMORY = ["a: nothing visited", "b: R1 visited", "c: R2 visited", "d: DONE", "e: FAILED"]

filename = sys.argv[1] if len(sys.argv) > 1 else "output/figure6_run0.csv"
steps = list(csv.DictReader(open(filename)))

fig, ax = plt.subplots(figsize=(6, 6))
draw_map(ax)
trail, = ax.plot([], [], "-", color="gray")
robot = ax.quiver([0], [0], [1], [0], color="black", scale=15)
label = ax.text(0.2, 9.5, "", fontsize=11)


def update(t):
    xs = [float(s["x1"]) for s in steps[: t + 1]]
    ys = [float(s["x2"]) for s in steps[: t + 1]]
    heading = float(steps[t]["x3"])
    trail.set_data(xs, ys)
    robot.set_offsets([[xs[-1], ys[-1]]])
    robot.set_UVC([math.cos(heading)], [math.sin(heading)])
    label.set_text(f"step {t}   memory {MEMORY[int(steps[t]['mem'])]}")
    return trail, robot, label


animation = FuncAnimation(fig, update, frames=len(steps), interval=300, repeat=False)

if "--gif" in sys.argv:
    output = filename.replace(".csv", ".gif")
    animation.save(output, writer="pillow", fps=4)
    print("Saved", output)
else:
    plt.show()
