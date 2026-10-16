import csv
import os
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.ticker

HERE = os.path.dirname(os.path.abspath(__file__))
RESULTS = os.path.join(HERE, "..", "results")
CSV = sys.argv[1] if len(sys.argv) > 1 else os.path.join(RESULTS, "benchmark.csv")

COLORS = ["#2a78d6", "#eb6834"]
INK = "#0b0b0b"
MUTED = "#52514e"
GRID = "#e1e0d9"
SURFACE = "#fcfcfb"

plt.rcParams.update({
    "figure.facecolor": SURFACE,
    "axes.facecolor": SURFACE,
    "axes.edgecolor": MUTED,
    "axes.labelcolor": INK,
    "axes.grid": True,
    "grid.color": GRID,
    "grid.linewidth": 0.8,
    "axes.spines.top": False,
    "axes.spines.right": False,
    "xtick.color": MUTED,
    "ytick.color": MUTED,
    "font.size": 11,
    "legend.frameon": False,
})


def label(n):
    e = len(str(n)) - 1
    return f"N = 10^{e}" if n == 10 ** e else f"N = {n}"


def load(path):
    data = {}
    with open(path) as f:
        for row in csv.DictReader(f):
            n = int(row["N"])
            data.setdefault(n, []).append((
                int(row["threads"]),
                float(row["min_time"]),
                float(row["speedup"]),
                float(row["efficiency"]),
            ))
    for n in data:
        data[n].sort()
    return data


def fit_serial_fraction(rows):
    num = 0.0
    den = 0.0
    for p, _, s, _ in rows:
        x = 1 - 1 / p
        y = 1 / s - 1 / p
        num += x * y
        den += x * x
    return num / den if den > 0 else 0.0


def amdahl(f, p):
    return 1 / (f + (1 - f) / p)


def end_offset(value, others):
    return (8, 4) if value >= max(others) else (8, -14)


def new_axes(title, ylabel, threads):
    fig, ax = plt.subplots(figsize=(7, 4.5))
    ax.set_title(title, loc="left", color=INK, fontsize=13)
    ax.set_xlabel("Threads (one per physical core)")
    ax.set_ylabel(ylabel)
    ax.set_xticks(threads)
    return fig, ax


def save(fig, name):
    path = os.path.join(RESULTS, name)
    fig.tight_layout()
    fig.savefig(path, dpi=150)
    plt.close(fig)
    print(f"wrote {os.path.relpath(path)}")


data = load(CSV)
ns = sorted(data)
threads = sorted({p for n in ns for p, *_ in data[n]})
pmax = max(threads)

fig, ax = new_axes("Speedup vs threads", "Speedup  T(best serial) / T(p)", threads)
ax.plot([1, pmax], [1, pmax], "--", color=MUTED, linewidth=1.5, label="Ideal (linear)")
for i, n in enumerate(ns):
    p = [r[0] for r in data[n]]
    s = [r[2] for r in data[n]]
    ax.plot(p, s, "-o", color=COLORS[i], linewidth=2, markersize=8, label=label(n))
    ax.annotate(f"{s[-1]:.2f}x", (p[-1], s[-1]),
                xytext=end_offset(s[-1], [data[m][-1][2] for m in ns]),
                textcoords="offset points", color=INK)
ax.set_ylim(0, pmax + 0.5)
ax.legend(loc="upper left")
save(fig, "speedup.png")

fig, ax = new_axes("Efficiency vs threads", "Efficiency  S(p) / p", threads)
ax.axhline(1.0, linestyle="--", color=MUTED, linewidth=1.5, label="Ideal (1.0)")
for i, n in enumerate(ns):
    p = [r[0] for r in data[n]]
    e = [r[3] for r in data[n]]
    ax.plot(p, e, "-o", color=COLORS[i], linewidth=2, markersize=8, label=label(n))
    ax.annotate(f"{e[-1]:.2f}", (p[-1], e[-1]),
                xytext=end_offset(e[-1], [data[m][-1][3] for m in ns]),
                textcoords="offset points", color=INK)
ax.set_ylim(0, 1.1)
ax.legend(loc="lower left")
save(fig, "efficiency.png")

fig, ax = new_axes("Execution time vs threads (log scale)", "Min wall-clock time (s)", threads)
ax.set_yscale("log")
ax.yaxis.set_major_formatter(matplotlib.ticker.FormatStrFormatter("%g"))
ax.yaxis.set_minor_formatter(matplotlib.ticker.NullFormatter())
for i, n in enumerate(ns):
    p = [r[0] for r in data[n]]
    t = [r[1] for r in data[n]]
    ax.plot(p, t, "-o", color=COLORS[i], linewidth=2, markersize=8, label=label(n))
    for x, y in zip(p, t):
        ax.annotate(f"{y:.3f} s", (x, y), xytext=(6, 6), textcoords="offset points",
                    color=INK, fontsize=9)
ax.legend(loc="upper right")
save(fig, "time.png")

fig, ax = new_axes("Measured speedup vs Amdahl's Law fit", "Speedup", threads)
ax.plot([1, pmax], [1, pmax], "--", color=MUTED, linewidth=1.5, label="Ideal (linear)")
fine = [1 + k * (pmax - 1) / 100 for k in range(101)]
print("N,threads,measured_speedup,amdahl_speedup")
for i, n in enumerate(ns):
    f = fit_serial_fraction(data[n])
    p = [r[0] for r in data[n]]
    s = [r[2] for r in data[n]]
    ax.plot(fine, [amdahl(f, x) for x in fine], ":", color=COLORS[i], linewidth=2,
            label=f"Amdahl, {label(n)}, f = {f:.3f}")
    ax.plot(p, s, "o", color=COLORS[i], markersize=8, label=f"Measured, {label(n)}")
    for x, y in zip(p, s):
        print(f"{n},{x},{y:.4f},{amdahl(f, x):.4f}")
    print(f"{n},fitted_f,{f:.4f},max_speedup_1_over_f,{1 / f:.1f}")
ax.set_ylim(0, pmax + 0.5)
ax.legend(loc="upper left", fontsize=9)
save(fig, "amdahl.png")
