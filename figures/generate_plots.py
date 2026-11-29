"""Regenerate the report figures from the console program and its equations."""

import argparse
import math
from pathlib import Path
import re
import subprocess

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.ticker import FixedLocator, ScalarFormatter
import numpy as np


C = 299_792_458
ETA = 376.730313
WR90 = (22.86, 10.16)
SQUARE = (20, 20)
INK = "#203146"
MUTED = "#576678"
GRID = "#e4ebf0"
BLUE = "#245b8d"
TEAL = "#0a726d"
ORANGE = "#a84a1c"
PALE = "#a5b0bf"


def run(binary, dimensions, frequency, m_max=3, n_max=3):
    a, b = dimensions
    user_input = f"{a} {b} {frequency} {m_max} {n_max}\n0\n"
    return subprocess.run(
        [binary], input=user_input, capture_output=True, text=True, check=True
    ).stdout


def parse_ranking(output):
    table = output.split("B. MODES SORTED BY CUTOFF FREQUENCY", 1)[1]
    table = table.split("Dominant mode", 1)[0]
    rows = re.findall(
        r"^\s*((?:TE|TM)\d\d)\s+(\d+\.\d+)\s+(Propagating|Evanescent|At cutoff)\s*$",
        table,
        flags=re.MULTILINE,
    )
    return [(name, float(cutoff), status) for name, cutoff, status in rows]


def modeled_cutoff(name, dimensions):
    a, b = dimensions
    m, n = (int(index) for index in name[2:])
    return C * math.hypot(m / (a / 1000), n / (b / 1000)) / (2 * 1e9)


def config(binary, dimensions, frequency, expected_count):
    rows = parse_ranking(run(binary, dimensions, frequency))
    if len(rows) != 24 or sum(row[2] == "Propagating" for row in rows) != expected_count:
        raise ValueError(f"Unexpected ranking for {dimensions} at {frequency} GHz.")
    for name, printed, _ in rows:
        if abs(modeled_cutoff(name, dimensions) - printed) > 0.000051:
            raise ValueError(f"Cutoff mismatch for {name} in {dimensions}.")
    return rows


def style(axis, grid_axis="x"):
    axis.grid(axis=grid_axis, color=GRID, linewidth=0.7, zorder=0)
    axis.spines[["top", "right", "left"]].set_visible(False)
    axis.spines["bottom"].set_color("#bfcad5")
    axis.tick_params(length=0, pad=5, colors=MUTED)


def save(figure, directory, filename):
    figure.savefig(directory / filename, format="pdf", metadata={"CreationDate": None})
    plt.close(figure)


def cutoff_ranks(directory, wr90, square):
    figure, axes = plt.subplots(1, 2, figsize=(6.4, 3.05))
    figure.subplots_adjust(left=0.090, right=0.985, top=0.84, bottom=0.26, wspace=0.30)
    for axis, rows, frequency, label in zip(
        axes, [wr90, square], [15, 16], ["WR-90 at 15 GHz", "Square guide at 16 GHz"]
    ):
        rows = rows[:10]
        names, values, states = zip(*rows)
        ranks = np.arange(len(names))
        colours = [TEAL if status == "Propagating" else PALE for status in states]
        style(axis)
        axis.hlines(ranks, 5, values, color=colours, linewidth=1.4, alpha=0.85)
        axis.scatter(values, ranks, color=colours, s=25, zorder=3)
        axis.axvline(frequency, color=ORANGE, linewidth=1.2, linestyle="--")
        axis.set(yticks=ranks, yticklabels=names, xlim=(5, 26), xticks=[5, 10, 15, 20, 25])
        axis.set_ylim(len(ranks) - 0.5, -0.55)
        axis.set_xlabel("Cutoff frequency (GHz)", labelpad=4)
        axis.set_title(label, loc="left", fontweight="bold", pad=9)
    legend = [
        Line2D([], [], color=TEAL, marker="o", linestyle="", label="Propagating"),
        Line2D([], [], color=PALE, marker="o", linestyle="", label="Evanescent"),
        Line2D([], [], color=ORANGE, linestyle="--", label="Operating frequency"),
    ]
    figure.legend(handles=legend, loc="lower center", bbox_to_anchor=(0.5, 0.035), ncol=3,
                  frameon=False, columnspacing=1.6)
    save(figure, directory, "cutoff_ranks.pdf")


def propagation_sweep(directory, wr90, square):
    figure, axis = plt.subplots(figsize=(6.4, 2.50))
    figure.subplots_adjust(left=0.10, right=0.97, top=0.88, bottom=0.22)
    style(axis, "both")
    for rows, geometry, colour, label in [
        (wr90, WR90, BLUE, "WR-90, 22.86 × 10.16 mm"),
        (square, SQUARE, TEAL, "Square guide, 20 × 20 mm"),
    ]:
        cutoffs = sorted(modeled_cutoff(name, geometry) for name, _, _ in rows)
        visible = [cutoff for cutoff in cutoffs if cutoff < 21]
        axis.step([4, *visible, 21], [0, *range(1, len(visible) + 1), len(visible)],
                  where="post", color=colour, linewidth=1.9, label=label)
    for frequency, count, colour, text, offset in [
        (10, 1, BLUE, "10 GHz · 1", (-9, 12)),
        (15, 3, BLUE, "15 GHz · 3", (9, -16)),
        (16, 6, TEAL, "16 GHz · 6", (-10, 9)),
    ]:
        axis.scatter(frequency, count, color=colour, s=42, edgecolor="white", linewidth=0.9,
                     zorder=4, clip_on=False)
        axis.annotate(text, (frequency, count), xytext=offset, textcoords="offset points",
                      ha="left" if offset[0] > 0 else "right", color=colour, fontweight="bold")
    axis.set(
        xlim=(4, 21), ylim=(-0.25, 12.6), xticks=[4, 6, 8, 10, 12, 14, 16, 18, 20],
        yticks=[0, 2, 4, 6, 8, 10, 12], xlabel="Operating frequency (GHz)",
        ylabel="Propagating modes",
    )
    axis.legend(loc="upper left", frameon=False)
    save(figure, directory, "propagation_sweep.pdf")


def normalized_group(frequency, cutoff):
    return np.sqrt(((frequency - cutoff) / frequency) * (1 + cutoff / frequency))


def dispersion_and_impedance(directory):
    figure, (dispersion, impedance) = plt.subplots(1, 2, figsize=(6.4, 3.15))
    figure.subplots_adjust(left=0.10, right=0.982, top=0.85, bottom=0.19, wspace=0.40)
    style(dispersion, "both")
    style(impedance, "both")
    dispersion.axvline(15, color=PALE, linewidth=1.0, linestyle="--")
    for name, family_label, colour in [
        ("TE10", r"TE$_{10}$", BLUE), ("TE20", r"TE$_{20}$", TEAL), ("TE01", r"TE$_{01}$", ORANGE)
    ]:
        cutoff = modeled_cutoff(name, WR90)
        f = np.linspace(cutoff, 21, 360)
        beta = (2 * math.pi / C) * f * 1e9 * normalized_group(f, cutoff)
        at_15 = (2 * math.pi / C) * 15e9 * normalized_group(15, cutoff)
        dispersion.plot(f, beta, color=colour, linewidth=1.6, label=family_label)
        dispersion.scatter(15, at_15, color=colour, s=18, zorder=4)
    dispersion.set(xlim=(5, 21), ylim=(0, 440), xticks=[5, 10, 15, 20],
                   xlabel="Operating frequency (GHz)", ylabel=r"Phase constant $\beta$ (rad/m)")
    dispersion.set_title("WR-90 dispersion", loc="left", fontweight="bold", pad=9)
    dispersion.legend(loc="upper left", frameon=False, labelspacing=0.20)

    cutoff = modeled_cutoff("TE11", SQUARE)
    f = np.linspace(cutoff + 0.24, 21, 360)
    s = normalized_group(f, cutoff)
    at_16 = normalized_group(16, cutoff)
    impedance.axvline(16, color=PALE, linewidth=1.0, linestyle="--")
    impedance.plot(f, ETA / s, color=TEAL, linewidth=1.6, label=r"TE$_{11}$")
    impedance.plot(f, ETA * s, color=ORANGE, linewidth=1.6, label=r"TM$_{11}$")
    impedance.axhline(ETA, color=PALE, linewidth=0.9, linestyle=":")
    impedance.scatter([16, 16], [ETA / at_16, ETA * at_16], color=[TEAL, ORANGE], s=18, zorder=4)
    impedance.set(yscale="log", xlim=(10, 21), ylim=(65, 2200), xticks=[10, 13, 16, 19],
                  xlabel="Operating frequency (GHz)", ylabel=r"Wave impedance ($\Omega$)")
    impedance.yaxis.set_major_locator(FixedLocator([100, 200, 400, 800, 1600]))
    impedance.yaxis.set_major_formatter(ScalarFormatter())
    impedance.tick_params(axis="y", which="minor", length=0)
    impedance.set_title("Square-guide impedance", loc="left", fontweight="bold", pad=9)
    impedance.legend(loc="upper right", frameon=False, labelspacing=0.20)
    save(figure, directory, "dispersion_and_impedance.pdf")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path, help="Compiled console waveguide analyser")
    args = parser.parse_args()
    binary = str(args.binary.resolve())
    directory = Path(__file__).resolve().parent
    plt.rcParams.update(
        {
            "font.family": "DejaVu Sans",
            "font.size": 8,
            "axes.labelsize": 8,
            "axes.titlesize": 9,
            "axes.labelcolor": INK,
            "axes.titlecolor": INK,
            "text.color": INK,
            "pdf.fonttype": 42,
        }
    )
    wr90 = config(binary, WR90, 15, 3)
    square = config(binary, SQUARE, 16, 6)
    config(binary, WR90, 10, 1)
    cutoff_ranks(directory, wr90, square)
    propagation_sweep(directory, wr90, square)
    dispersion_and_impedance(directory)


if __name__ == "__main__":
    main()
