# Rectangular Waveguide Mode Analyser

Program for ECT 307. It lists the TE and TM modes of an air-filled rectangular
waveguide with perfectly conducting walls, sorts them by cutoff frequency and
works out what happens at a given operating frequency.

For every mode it reports the cutoff frequency, whether the mode is propagating,
evanescent or at cutoff, and for the propagating ones the phase constant, phase
velocity, group velocity and the TE or TM wave impedance.

## Files

| File | What it is |
| --- | --- |
| `waveguide.cpp` | console version (C++17) |
| `waveguide_gui.cpp` | Windows GUI version (Win32, no libraries) |
| `report.tex`, `report.pdf` | project report and its LaTeX source |
| `figures/` | TikZ flowcharts, vector plots, and the plot-generation script |
| `flowchart.png`, `flowchart.mmd` | original program flowchart assets |
| `plan.md` | notes the report was written from |
| `runs/` | program output for the three test configurations |
| `screenshots/` | terminal captures used in the report |
| `logo.png` | logo used on the report title page |

## Console version

```
g++ -std=c++17 -Wall -Wextra -O2 waveguide.cpp -o waveguide
./waveguide
```

The five inputs go on one line: broad side `a` (mm), narrow side `b` (mm),
frequency `f` (GHz), and the index limits `m_max` and `n_max` (0 to 100).

```
22.86 10.16 15 3 3
```

The program prints the generated modes, the sorted table with the status of each
mode, the propagation parameters, the dominant mode, the first five modes, the
modes with identical cutoffs, and then a search menu (find by name, cutoff below
a frequency, cutoff in a range, propagating modes at another frequency).

This version needs C++17 (the input helper uses a fold expression). With an
older compiler use the GUI version or update the compiler.

## GUI version

```
g++ -std=c++11 waveguide_gui.cpp -o waveguide_gui.exe -mwindows -lcomctl32
```

It opens a normal Windows window with five input boxes, an **Analyse** button,
a table of all modes and a short summary line. Same calculations and same
ordering as the console version.

## Formulas

Cutoff frequency of mode (m, n):

```
fc = (c / 2) * sqrt((m/a)^2 + (n/b)^2)
```

TE modes exist when m and n are not both zero; TM modes need m >= 1 and n >= 1.

At the operating frequency f, with s = sqrt(1 - (fc/f)^2):

```
beta = (2*pi*f/c) * s        vp = c / s        vg = c * s
Z_TE = eta / s               Z_TM = eta * s
```

c = 299792458 m/s, eta = 376.730313 ohm. Every propagating mode satisfies
vp * vg = c^2.

## Sorting and searching

Modes are sorted with merge sort (O(N log N), stable), ordering by cutoff,
then TE before TM, then by m and n. Searching a mode by name is linear; the
cutoff range queries use binary search on the sorted list. A cutoff query costs
O(log N) to find the bounds plus O(k) to print its k matches.

## Sample run

```
a = 22.86 mm, b = 10.16 mm, f = 15 GHz, m_max = n_max = 3
```

24 modes are generated (15 TE, 9 TM). The dominant mode is TE10 at 6.5571 GHz
and 3 of the 24 modes propagate at 15 GHz. The mode closest to cutoff, TE01,
has the highest phase velocity and the lowest group velocity. Full output is in
`runs/config1_raw.txt`; the same guide at 10 GHz is in `runs/config3_raw.txt`
and the square guide (20 x 20 mm at 16 GHz) in `runs/config2_raw.txt`.

## Rebuilding the report

```
pdflatex report.tex
pdflatex report.tex
```

The second run resolves cross-references. The title page and team roster
are defined in the `titlepage` environment in `report.tex`.

The report includes the generated PDF plots. To regenerate them after building
the console version, run the following command with NumPy and Matplotlib
installed.

```sh
python3 figures/generate_plots.py ./waveguide
```

The script runs the three report configurations, checks the console's cutoff
tables against the waveguide equation, and writes the three PDFs under
`figures/`.
