# Rectangular Waveguide Mode Analyser
### Programming Project Report: ECT 307

> **What this report contains:** algorithm and pseudocode, flowchart, complete source code,
> output screenshots for two different waveguides, and observations with conclusions.
> All screenshots were produced by running the program in this report. Nothing is mocked up.

---

## Contents

1. [Aim](#1-aim)
2. [Theory](#2-theory-in-one-page)
3. [Data structures used](#3-data-structures-used)
4. [Algorithm and pseudocode](#4-algorithm-and-pseudocode)
5. [Flowchart](#5-flowchart)
6. [Time complexity](#6-time-complexity)
7. [Complete source code](#7-complete-source-code)
8. [How to compile and run](#8-how-to-compile-and-run)
9. [Output screenshots](#9-output-screenshots)
10. [Observations](#10-observations)
11. [Conclusions](#11-conclusions)
12. [Requirement checklist](#12-requirement-checklist)

---

## 1. Aim

Write a program that studies how waves travel in an **air-filled rectangular waveguide with perfectly conducting walls**.

The user gives:

| Input | Meaning | Unit |
|---|---|---|
| `a` | broad (wide) dimension | mm |
| `b` | narrow dimension (`a >= b`) | mm |
| `f` | operating frequency | GHz |
| `m_max`, `n_max` | highest mode indices to consider (0 to 100) | none |

The program then:

1. generates every valid **TE** and **TM** mode up to those limits,
2. **sorts** them by cutoff frequency,
3. works out which modes **propagate** at `f` and their phase constant, velocities and impedance,
4. lets the user **search** the results.

---

## 2. Theory in one page

A mode is labelled by two whole numbers `(m, n)`. Not every pair is allowed:

```
TE modes :  m and n are not both zero          (example: TE10, TE01, TE11)
TM modes :  m >= 1  AND  n >= 1                (example: TM11, TM21)
```

### Step 1: cutoff frequency (the "door" a mode must pass)

```
fc = (c / 2) * sqrt( (m/a)^2 + (n/b)^2 )
```

### Step 2: is the mode travelling at frequency f?

| Condition | Status | Meaning |
|---|---|---|
| `f < fc` | **Evanescent** | wave dies out quickly, nothing is carried |
| `f = fc` | **At cutoff** | borderline, no propagation |
| `f > fc` | **Propagating** | wave travels along the guide |

### Step 3: propagation parameters (only when `f > fc`)

First compute one helper number `s`:

```
s = sqrt( 1 - (fc / f)^2 )          (always between 0 and 1)
```

Then everything follows from `s`:

```
Phase constant      beta = (2 * pi * f / c) * s        (rad/m)
Phase velocity      vp   = c / s                       (m/s)    -> always larger than c
Group velocity      vg   = c * s                       (m/s)    -> always smaller than c
TE wave impedance   Z_TE = eta / s                     (ohm)
TM wave impedance   Z_TM = eta * s                     (ohm)
```

Constants used:

```
c   = 299 792 458 m/s        (speed of light)
eta = 376.730313 ohm         (impedance of free space)
```

A useful check that holds for every propagating mode:

```
vp * vg = c^2
```

---

## 3. Data structures used

| Need | Structure | Why |
|---|---|---|
| One mode with all its data | `struct Mode` | keeps family, indices, cutoff and results together as one record |
| Many modes | `std::vector<Mode>` | dynamic array: easy to sort, index and binary-search |
| Status of a mode | `enum class Status` | readable names instead of magic numbers |

```cpp
struct Mode {
    std::string family;          // "TE" or "TM"
    int m, n;                    // mode indices
    double cutoffHz;             // cutoff frequency
    Status status;               // Evanescent / At cutoff / Propagating
    double beta, phase, group;   // phase constant, vp, vg
    double impedance;            // Z_TE or Z_TM (depends on family)
};
```

**No duplicates:** each `(family, m, n)` is created exactly once, because the loops visit every `(m, n)` pair once and TE and TM are separate families.

---

## 4. Algorithm and pseudocode

### Main idea in five steps

```
1. READ and CHECK the inputs
2. GENERATE all valid TE and TM modes          -> unsorted list
3. SORT the list by cutoff frequency           -> merge sort
4. ANALYSE every mode at the operating frequency
5. PRINT results, then open the SEARCH MENU
```

### 4.1 Generate modes

```
PROCEDURE GenerateModes(a, b, m_max, n_max)
    modes <- empty list
    FOR m FROM 0 TO m_max DO
        FOR n FROM 0 TO n_max DO
            fc <- (c / 2) * sqrt( (m/a)^2 + (n/b)^2 )
            IF (m != 0) OR (n != 0) THEN  add TE(m, n, fc) to modes
            IF (m != 0) AND (n != 0) THEN add TM(m, n, fc) to modes
        END FOR
    END FOR
    RETURN modes
END PROCEDURE
```

### 4.2 Sort by cutoff frequency (merge sort)

```
PROCEDURE MergeSort(list, left, right)
    IF right - left < 2 THEN RETURN                 // 0 or 1 item is already sorted
    mid <- (left + right) / 2
    MergeSort(list, left, mid)                      // sort left half
    MergeSort(list, mid, right)                     // sort right half
    i <- left;  j <- mid
    FOR k FROM left TO right - 1 DO                 // merge the two sorted halves
        IF j = right OR (i < mid AND list[i] comes before or equal to list[j]) THEN
            temp[k] <- list[i];  i <- i + 1
        ELSE
            temp[k] <- list[j];  j <- j + 1
    END FOR
    copy temp[left .. right-1] back into list
END PROCEDURE
```

"Comes before" means: smaller `fc` first. If `fc` is equal, TE before TM, then smaller `m`, then smaller `n`.

### 4.3 Analyse one mode at frequency f

```
PROCEDURE Analyse(mode, f)
    IF f is equal to mode.fc THEN
        mode.status <- At cutoff
    ELSE IF f > mode.fc THEN
        s <- sqrt( 1 - (mode.fc / f)^2 )
        mode.status    <- Propagating
        mode.beta      <- (2 * pi * f / c) * s
        mode.phase     <- c / s
        mode.group     <- c * s
        IF mode is TE THEN mode.impedance <- eta / s
        ELSE               mode.impedance <- eta * s
    ELSE
        mode.status <- Evanescent
END PROCEDURE
```

### 4.4 Dominant mode, first five, identical cutoffs

```
dominant     <- first mode(s) in the sorted list (lowest fc)
first five   <- first 5 entries of the sorted list
identical    <- neighbours in the sorted list whose fc differ by <= 1 MHz
                (sorting puts equal cutoffs side by side, so one pass is enough)
```

### 4.5 Count propagating modes, highest vp, lowest vg

```
count <- number of modes with status = Propagating
best  <- propagating mode(s) with the HIGHEST cutoff
```

Why the same mode answers both questions: at a fixed `f`, a larger `fc` makes `s` smaller, so `vp = c/s` grows and `vg = c*s` shrinks.

### 4.6 Searching

```
PROCEDURE FindByName(list, name)                     // linear search, O(N)
    FOR each mode in list DO
        IF mode.name = name THEN RETURN mode
    RETURN "not found"

PROCEDURE LowerBound(list, target)                   // binary search, O(log N)
    left <- 0;  right <- size of list
    WHILE left < right DO
        mid <- (left + right) / 2
        IF list[mid].fc < target THEN left <- mid + 1
        ELSE                          right <- mid
    RETURN left                                      // first index with fc >= target

PROCEDURE ModesInRange(list, low, high)              // needs the SORTED list
    first <- LowerBound(list, low)
    last  <- UpperBound(list, high)                  // first index with fc > high
    RETURN list[first .. last-1]
```

The menu's "below a frequency" search is the same idea with `first = 0`.
The menu's "propagating modes at another frequency" runs `Analyse` again on a **copy** of the list, so the original results are never changed.

---

## 5. Flowchart

![Flowchart of the overall program](flowchart.png)

<details>
<summary>Same flowchart as Mermaid code (renders on GitHub and in VS Code with a Mermaid extension)</summary>

```mermaid
flowchart TD
    A([START]) --> B[/"Input: a, b, f, m_max, n_max"/]
    B --> C{"Input valid?<br/>a >= b > 0, f > 0,<br/>0 <= indices <= 100"}
    C -- No --> B
    C -- Yes --> D["<b>A. Generate modes</b><br/>for m = 0..m_max, n = 0..n_max<br/>TE if m or n is non-zero<br/>TM if m and n are both non-zero<br/>fc = (c/2) * sqrt((m/a)^2 + (n/b)^2)"]
    D --> E[/"Display list of generated modes"/]
    E --> F["<b>B. Merge sort</b> modes by fc<br/>O(N log N)"]
    F --> G["<b>C. For each mode</b> compare f with fc"]
    G --> H{"f > fc ?"}
    H -- "f < fc" --> I["Status = Evanescent"]
    H -- "f = fc" --> J["Status = At cutoff"]
    H -- "f > fc" --> K["Status = Propagating<br/>s = sqrt(1 - (fc/f)^2)<br/>beta, vp, vg, Z_TE or Z_TM"]
    I --> L
    J --> L
    K --> L["Next mode"]
    L --> M{"More modes?"}
    M -- Yes --> G
    M -- No --> N[/"Display sorted table, dominant mode,<br/>first five, identical cutoffs,<br/>propagation table, counts,<br/>highest vp and lowest vg"/]
    N --> O["<b>D. Search menu</b>"]
    O --> P{"Choice"}
    P -- "1 Name" --> Q["Linear search O(N)"]
    P -- "2 Below f" --> R["Binary search O(log N)"]
    P -- "3 Range" --> R
    P -- "4 New frequency" --> S["Re-analyse a copy at new f"]
    Q --> T[/"Show result"/]
    R --> T
    S --> T
    T --> O
    P -- "0 Exit" --> U([END])
```

</details>

---

## 6. Time complexity

Let **N** = number of modes. For limits `m_max` and `n_max`:

```
N = (m_max + 1)(n_max + 1) - 1      (TE modes)
  +  m_max * n_max                  (TM modes)

Example: m_max = n_max = 3  ->  15 + 9 = 24 modes
Largest allowed (100, 100)  ->  10 200 + 10 000 = 20 200 modes
```

### Why merge sort is O(N log N)

```
Each "level" of splitting touches every mode once   ->  N work per level
The list is halved until single items remain        ->  log2(N) levels

Total work = N x log2(N)
```

Written as a recurrence: `T(N) = 2 T(N/2) + N`, which solves to `T(N) = O(N log N)`.

| Case | Time | Note |
|---|---|---|
| Best | O(N log N) | |
| Average | O(N log N) | |
| Worst | O(N log N) | no bad inputs, unlike simple quicksort |
| Extra memory | O(N) | the temporary buffer |
| Stable | Yes | equal items keep their order |

For the biggest case (N = 20 200) that is only about 20 200 x 14.3 = **290 000 comparisons**, which is instant.

### Complexity of everything

| Part | Complexity |
|---|---|
| Generate modes | O(m_max x n_max) = O(N) |
| Merge sort | **O(N log N)** (dominates the program) |
| Analyse all modes | O(N) |
| Search by name (linear) | O(N) |
| Search by cutoff (binary) | O(log N) |
| Identical-cutoff scan | O(N) |

**Why merge sort?** Its speed is guaranteed in every case, it is stable, and it is easy to explain with the "split, sort, merge" idea.

---

## 7. Complete source code

File name: `waveguide.cpp` (C++17, no external libraries).

```cpp
// ============================================================================
//  Rectangular Waveguide Mode Analyser  (air-filled, perfect conductor walls)
//  ECT 307
//
//  Data structure : struct Mode  +  std::vector<Mode>
//  Sorting        : Merge sort            -> O(N log N) time, O(N) extra space
//  Searching      : Linear search (name)  -> O(N)
//                   Binary search (range) -> O(log N)
// ============================================================================
#include <algorithm>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

// ---------------------------- Physical constants ----------------------------
constexpr double c   = 299792458.0;        // speed of light          (m/s)
constexpr double eta = 376.730313;         // free-space impedance    (ohm)
constexpr double GHz = 1e9;                // 1 GHz in Hz
constexpr double pi  = 3.141592653589793;

enum class Status { evanescent, cutoff, propagating };

// One record per mode: identity, cutoff, and propagation results.
struct Mode {
    std::string family;                    // "TE" or "TM"
    int m, n;                              // mode indices
    double cutoffHz;                       // cutoff frequency fc (Hz)
    Status status = Status::evanescent;    // state at the operating frequency
    double beta = 0;                       // phase constant      (rad/m)
    double phase = 0;                      // phase velocity vp   (m/s)
    double group = 0;                      // group velocity vg   (m/s)
    double impedance = 0;                  // wave impedance      (ohm)

    // Display name: TE10, TM11 ... (TE(10,1) if an index is 10 or more)
    std::string name() const {
        if (m < 10 && n < 10)
            return family + std::to_string(m) + std::to_string(n);
        return family + "(" + std::to_string(m) + "," + std::to_string(n) + ")";
    }
};

// ------------------------------ Input helper --------------------------------
// Reads one whole line and extracts the requested values from it.
// Fails if the line has missing values or extra junk after them.
template <typename... T>
bool readLine(T&... values) {
    std::string line;
    if (!std::getline(std::cin, line)) return false;
    std::istringstream input(line);
    if (!(input >> ... >> values)) return false;
    return (input >> std::ws).eof();
}

// ----------------------- A. Mode generation (no duplicates) -----------------
//  fc = (c/2) * sqrt( (m/a)^2 + (n/b)^2 )
//  TE modes : m, n not both zero.   TM modes : m >= 1 and n >= 1.
std::vector<Mode> generate(double a, double b, int maxM, int maxN) {
    std::vector<Mode> modes;
    for (int m = 0; m <= maxM; ++m) {
        for (int n = 0; n <= maxN; ++n) {
            const double cutoff = (c / 2) * std::hypot(m / a, n / b);
            if (m || n) modes.push_back({"TE", m, n, cutoff});
            if (m && n) modes.push_back({"TM", m, n, cutoff});
        }
    }
    return modes;
}

// ----------------------- B. Sorting: merge sort -----------------------------
// Order by cutoff; ties broken by family (TE first), then m, then n.
bool precedes(const Mode& a, const Mode& b) {
    return std::tie(a.cutoffHz, a.family, a.m, a.n) <
           std::tie(b.cutoffHz, b.family, b.m, b.n);
}

// Split in halves, sort each half, merge them.  log2(N) levels x N work each.
void mergeSort(std::vector<Mode>& modes, std::vector<Mode>& buffer,
               size_t left, size_t right) {
    if (right - left < 2) return;                      // 0 or 1 item: sorted
    const size_t mid = left + (right - left) / 2;
    mergeSort(modes, buffer, left, mid);
    mergeSort(modes, buffer, mid, right);
    size_t i = left, j = mid;
    for (size_t k = left; k < right; ++k) {            // merge two sorted halves
        if (j == right || (i < mid && !precedes(modes[j], modes[i])))
            buffer[k] = modes[i++];
        else
            buffer[k] = modes[j++];
    }
    for (size_t k = left; k < right; ++k) modes[k] = buffer[k];
}

// Frequencies equal within a tiny relative tolerance (floating-point safe).
bool equalFrequency(double a, double b) {
    return std::abs(a - b) <= 1e-12 * std::max(a, b);
}

// ----------------------- C. Propagation characteristics ---------------------
//  s    = sqrt(1 - (fc/f)^2)
//  beta = (2*pi*f/c) * s        vp = c / s        vg = c * s
//  Z_TE = eta / s               Z_TM = eta * s
void analyse(Mode& mode, double frequency) {
    mode.status = Status::evanescent;                  // reset previous results
    mode.beta = mode.phase = mode.group = mode.impedance = 0;
    const double fc = mode.cutoffHz;
    if (equalFrequency(frequency, fc)) {               // exactly at cutoff
        mode.status = Status::cutoff;
    } else if (frequency > fc) {                       // above cutoff
        // (f-fc)/f * (1+fc/f) is the same as 1-(fc/f)^2 but more accurate
        const double s = std::sqrt(((frequency - fc) / frequency) *
                                   (1 + fc / frequency));
        mode.status = Status::propagating;
        mode.beta = (2 * pi / c) * frequency * s;
        mode.phase = c / s;
        mode.group = c * s;
        mode.impedance = (mode.family == "TE") ? eta / s : eta * s;
    }
}

// ----------------------- D. Binary search on cutoff -------------------------
// lower bound (upper=false): index of first mode with fc >= target
// upper bound (upper=true) : index of first mode with fc >  target
size_t cutoffBound(const std::vector<Mode>& modes, double target, bool upper) {
    size_t left = 0, right = modes.size();
    while (left < right) {
        const size_t mid = left + (right - left) / 2;
        const double fc = modes[mid].cutoffHz;
        const bool same = equalFrequency(fc, target);
        const bool goRight = upper ? (fc < target || same)
                                   : (fc < target && !same);
        if (goRight) left = mid + 1; else right = mid;
    }
    return left;
}

// ------------------------------ Printing helpers ----------------------------
const char* statusText(Status s) {
    if (s == Status::propagating) return "Propagating";
    if (s == Status::cutoff)      return "At cutoff";
    return "Evanescent";
}

void banner(const std::string& title) {
    std::cout << "\n" << std::string(72, '=') << "\n " << title << "\n"
              << std::string(72, '=') << "\n";
}

// Simple table: Mode | fc | Status   (rows first..last-1)
void printModeTable(const std::vector<Mode>& modes, size_t first, size_t last) {
    if (first >= last) { std::cout << "  No matching modes.\n"; return; }
    std::cout << "  Mode        fc (GHz)    Status\n"
              << "  " << std::string(36, '-') << "\n";
    for (size_t i = first; i < last; ++i)
        std::cout << "  " << std::left << std::setw(10) << modes[i].name()
                  << std::right << std::fixed << std::setprecision(4)
                  << std::setw(10) << modes[i].cutoffHz / GHz << "    "
                  << statusText(modes[i].status) << '\n';
}

// Format a number with fixed decimals (used for the impedance columns).
std::string num(double v, int decimals) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(decimals) << v;
    return out.str();
}

// Table of propagation parameters (propagating modes only).
// Velocities are shown in units of 10^8 m/s so the numbers stay short.
void printPropagationTable(const std::vector<Mode>& modes) {
    std::cout << "  Mode       fc(GHz)  beta(rad/m)  vp(1e8 m/s)  vg(1e8 m/s)"
                 "  Z_TE(ohm)  Z_TM(ohm)\n"
              << "  " << std::string(79, '-') << "\n";
    for (const auto& mode : modes) {
        if (mode.status != Status::propagating) continue;
        const bool te = mode.family == "TE";
        std::cout << "  " << std::left << std::setw(9) << mode.name()
                  << std::right << std::fixed
                  << std::setprecision(4) << std::setw(9) << mode.cutoffHz / GHz
                  << std::setprecision(2) << std::setw(13) << mode.beta
                  << std::setprecision(4) << std::setw(13) << mode.phase / 1e8
                  << std::setw(13) << mode.group / 1e8
                  << std::setw(11) << (te ? num(mode.impedance, 2) : "-")
                  << std::setw(11) << (te ? "-" : num(mode.impedance, 2))
                  << '\n';
    }
}

// List of generated modes (before sorting), 8 per line.
void printGenerated(const std::vector<Mode>& modes) {
    int te = 0, tm = 0;
    for (const auto& mode : modes) (mode.family == "TE" ? te : tm)++;
    std::cout << "  TE modes: " << te << "    TM modes: " << tm
              << "    Total: " << modes.size() << "\n\n  ";
    for (size_t i = 0; i < modes.size(); ++i) {
        std::cout << std::left << std::setw(9) << modes[i].name();
        if ((i + 1) % 8 == 0 && i + 1 < modes.size()) std::cout << "\n  ";
    }
    std::cout << "\n";
}

// Dominant mode, first five modes, identical / nearly identical cutoffs.
void printRanking(const std::vector<Mode>& modes) {
    std::cout << "\n  Dominant mode (lowest cutoff):";
    for (const auto& mode : modes) {
        if (!equalFrequency(mode.cutoffHz, modes.front().cutoffHz)) break;
        std::cout << ' ' << mode.name();
    }
    std::cout << "\n  First five modes             :";
    for (size_t i = 0; i < std::min<size_t>(5, modes.size()); ++i)
        std::cout << ' ' << modes[i].name();

    // Because the list is sorted, equal cutoffs sit next to each other.
    std::cout << "\n\n  Modes with identical / nearly identical cutoff (within 1 MHz):\n";
    bool found = false;
    for (size_t i = 0; i < modes.size();) {
        size_t j = i + 1;
        while (j < modes.size() &&
               modes[j].cutoffHz - modes[j - 1].cutoffHz <= 1e6) ++j;
        if (j - i > 1) {
            found = true;
            std::cout << "    ";
            for (size_t k = i; k < j; ++k)
                std::cout << modes[k].name() << (k + 1 < j ? ", " : "");
            std::cout << "  ->  fc = " << std::fixed << std::setprecision(4)
                      << modes[i].cutoffHz / GHz << " GHz  ("
                      << (equalFrequency(modes[i].cutoffHz, modes[j - 1].cutoffHz)
                              ? "identical" : "nearly identical") << ")\n";
        }
        i = j;
    }
    if (!found) std::cout << "    None\n";
}

// Count of propagating modes + highest vp + lowest vg.
void printPropagationSummary(const std::vector<Mode>& modes) {
    size_t count = 0;
    double highestCutoff = 0;
    for (const auto& mode : modes) {
        if (mode.status != Status::propagating) continue;
        ++count;
        highestCutoff = mode.cutoffHz;      // sorted, so the last one is highest
    }
    std::cout << "\n  Propagating modes: " << count << " of " << modes.size()
              << "   (others are Evanescent / At cutoff)\n";
    if (!count) return;
    // At a fixed f, a higher cutoff gives a larger vp and a smaller vg.
    std::cout << "  Highest phase velocity and lowest group velocity:";
    for (const auto& mode : modes)
        if (mode.status == Status::propagating &&
            equalFrequency(mode.cutoffHz, highestCutoff))
            std::cout << ' ' << mode.name();
    std::cout << "\n";
}

// ------------------------------ D. Search menu ------------------------------
void searches(const std::vector<Mode>& modes, double frequency) {
    int choice;
    while (true) {
        std::cout << "\n  1  Find a mode by name\n"
                     "  2  Modes with cutoff below a frequency\n"
                     "  3  Modes with cutoff inside a range\n"
                     "  4  Propagating modes at another frequency\n"
                     "  0  Exit\n  Choice: ";
        if (!readLine(choice)) {
            if (std::cin.eof()) return;
            std::cout << "  Please enter a menu number.\n";
            continue;
        }
        if (choice == 0) return;

        if (choice == 1) {                                 // linear search
            std::string name;
            std::cout << "  Mode name (e.g. TM11): ";
            if (!readLine(name)) continue;
            for (auto& ch : name) ch = (char)std::toupper((unsigned char)ch);
            size_t i = 0;
            while (i < modes.size() && modes[i].name() != name) ++i;
            if (i == modes.size()) { std::cout << "  Mode not found.\n"; continue; }
            printModeTable(modes, i, i + 1);
            if (modes[i].status == Status::propagating) {
                std::vector<Mode> one{modes[i]};
                std::cout << "\n";
                printPropagationTable(one);
            }
        } else if (choice == 2 || choice == 3) {           // binary search
            double low = 0, high;
            std::cout << (choice == 2 ? "  Frequency (GHz): "
                                      : "  Low and high frequency (GHz): ");
            const bool valid = choice == 2 ? readLine(high) : readLine(low, high);
            if (!valid || !std::isfinite(low * GHz) || !std::isfinite(high * GHz) ||
                low < 0 || high <= 0 || low > high) {
                std::cout << "  Enter a positive frequency or an ordered range.\n";
                continue;
            }
            printModeTable(modes, cutoffBound(modes, low * GHz, false),
                           cutoffBound(modes, high * GHz, choice == 3));
        } else if (choice == 4) {                          // new frequency
            double f2;
            std::cout << "  Frequency (GHz): ";
            if (!readLine(f2) || !std::isfinite(f2 * GHz) || f2 <= 0) {
                std::cout << "  Enter a positive frequency.\n";
                continue;
            }
            auto copy = modes;                             // keep original intact
            for (auto& mode : copy) analyse(mode, f2 * GHz);
            std::cout << "\n  At f = " << f2 << " GHz";
            printPropagationSummary(copy);
            std::cout << "\n";
            printPropagationTable(copy);
        } else {
            std::cout << "  Choose 0, 1, 2, 3 or 4.\n";
        }
    }
    (void)frequency;
}

// ---------------------------------- main ------------------------------------
int main() {
    double a, b, frequency;
    int maxM, maxN;
    std::cout << "RECTANGULAR WAVEGUIDE ANALYSER  (air-filled, perfect conductor)\n\n";
    while (true) {
        std::cout << "Enter  a(mm)  b(mm)  f(GHz)  m_max  n_max\n"
                     "(example: 22.86 10.16 10 3 3): ";
        if (readLine(a, b, frequency, maxM, maxN) &&
            std::isfinite(a) && std::isfinite(b) &&
            std::isfinite(frequency * GHz) && a >= b &&
            b >= 1e-290 && frequency > 0 &&
            maxM >= 0 && maxM <= 100 && maxN >= 0 && maxN <= 100) break;
        if (std::cin.eof()) return 0;
        std::cout << "Invalid input: need a >= b > 0, f > 0, indices 0 to 100.\n\n";
    }

    // 1. Generate -> 2. Sort -> 3. Analyse at the operating frequency
    auto modes = generate(a / 1000, b / 1000, maxM, maxN);   // mm -> m
    banner("INPUT");
    std::cout << std::defaultfloat << std::setprecision(10)
              << "  Guide size : a = " << a << " mm,  b = " << b << " mm\n"
              << "  Frequency  : f = " << frequency << " GHz\n"
              << "  Limits     : m up to " << maxM << ",  n up to " << maxN << "\n";

    banner("A. GENERATED MODES (before sorting)");
    printGenerated(modes);

    std::vector<Mode> buffer(modes.size());
    mergeSort(modes, buffer, 0, modes.size());
    for (auto& mode : modes) analyse(mode, frequency * GHz);

    if (modes.empty()) { std::cout << "\nNo valid modes for these limits.\n"; return 0; }

    banner("B. MODES SORTED BY CUTOFF FREQUENCY  (status at f = " +
           [&] { std::ostringstream s; s << frequency; return s.str(); }() + " GHz)");
    printModeTable(modes, 0, modes.size());
    printRanking(modes);

    banner("C. PROPAGATION PARAMETERS  (propagating modes only)");
    printPropagationTable(modes);
    printPropagationSummary(modes);

    banner("D. SEARCH MENU");
    searches(modes, frequency);
}
```

---

## 8. How to compile and run

```bash
g++ -std=c++17 -Wall -Wextra -O2 waveguide.cpp -o waveguide
./waveguide
```

Type the five inputs on **one line**, separated by spaces:

```
Enter  a(mm)  b(mm)  f(GHz)  m_max  n_max
(example: 22.86 10.16 10 3 3):
```

### How to read the terminal output

| Section | What it shows |
|---|---|
| **INPUT** | the values you typed, repeated back |
| **A. GENERATED MODES** | TE and TM counts and the list before sorting |
| **B. SORTED BY CUTOFF** | table of every mode, lowest `fc` first, with its status; then the dominant mode, first five modes, and modes with identical cutoffs |
| **C. PROPAGATION PARAMETERS** | only the propagating modes: `beta`, `vp`, `vg`, `Z_TE` or `Z_TM`; then the count and the highest-`vp` / lowest-`vg` mode |
| **D. SEARCH MENU** | find by name, cutoff below a frequency, cutoff in a range, or propagating modes at a new frequency |

Notes on units: velocities are printed in **units of 10^8 m/s** (so `3.3333` means 3.3333 x 10^8 m/s). In the `Z_TE` / `Z_TM` columns a `-` means "not applicable for this mode type".

---

## 9. Output screenshots

Two different waveguides are tested. Green text in the screenshots is what the user typed.

| | Waveguide | a (mm) | b (mm) | f (GHz) | m_max, n_max |
|---|---|---|---|---|---|
| **Config 1** | standard rectangular guide (a = 2b, WR-90 size) | 22.86 | 10.16 | 15 | 3, 3 |
| **Config 2** | square guide (a = b) | 20 | 20 | 16 | 3, 3 |

### Configuration 1: `a = 22.86 mm, b = 10.16 mm, f = 15 GHz`

**1a. Input and list of generated modes** (24 modes: 15 TE and 9 TM)

![Config 1: input and generated modes](screenshots/config1_1_input_and_generated_modes.png)

**1b. Sorted cutoff table, dominant mode, first five modes, identical cutoffs**

![Config 1: sorted table and ranking](screenshots/config1_2_sorted_table_and_ranking.png)

**1c. Propagation parameters, count, highest vp and lowest vg**

![Config 1: propagation results](screenshots/config1_3_propagation_results.png)

**1d. Search menu: find a mode by name, then cutoff below a frequency**

![Config 1: search menu part 1](screenshots/config1_4_search_menu_part1.png)

![Config 1: search menu part 2](screenshots/config1_5_search_menu_part2.png)

**1e. Search menu: cutoff in a range, and propagating modes at another frequency (20 GHz)**

![Config 1: search menu part 3](screenshots/config1_6_search_menu_part3.png)

### Configuration 2: `a = 20 mm, b = 20 mm, f = 16 GHz`

**2a. Input and list of generated modes**

![Config 2: input and generated modes](screenshots/config2_1_input_and_generated_modes.png)

**2b. Sorted cutoff table, dominant modes, first five modes, identical cutoffs**

![Config 2: sorted table and ranking](screenshots/config2_2_sorted_table_and_ranking.png)

**2c. Propagation parameters, count, highest vp and lowest vg**

![Config 2: propagation results](screenshots/config2_3_propagation_results.png)

**2d. Search menu**

![Config 2: search menu part 1](screenshots/config2_4_search_menu_part1.png)

![Config 2: search menu part 2](screenshots/config2_5_search_menu_part2.png)

---

## 10. Observations

### 10.1 Results at a glance

| | Config 1 (22.86 x 10.16 mm, 15 GHz) | Config 2 (20 x 20 mm, 16 GHz) |
|---|---|---|
| Modes generated | 24 (15 TE + 9 TM) | 24 (15 TE + 9 TM) |
| Dominant mode | **TE10**, fc = 6.5571 GHz | **TE01 and TE10**, fc = 7.4948 GHz |
| First five modes | TE10, TE20, TE01, TE11, TM11 | TE01, TE10, TE11, TM11, TE02 |
| Propagating at f | **3 of 24**: TE10, TE20, TE01 | **6 of 24**: TE01, TE10, TE11, TM11, TE02, TE20 |
| Highest vp / lowest vg | **TE01** (vp = 16.6070, vg = 0.5412 x 10^8 m/s) | **TE02 and TE20** (vp = 8.5722, vg = 1.0485 x 10^8 m/s) |
| Closest mode above f | TE11 / TM11 at 16.1451 GHz | TE12, TE21, TM12, TM21 at 16.7589 GHz |

### 10.2 Observations from the outputs

1. **The dominant mode is TE10 when a > b.** In Config 1 it has the lowest cutoff, 6.5571 GHz. Below this frequency nothing propagates at all.

2. **Modes below cutoff are labelled Evanescent.** At 15 GHz, 21 of the 24 modes in Config 1 are evanescent. Only 3 modes carry power.

3. **TE and TM modes share cutoffs.** TE11 and TM11 have exactly the same `fc` (16.1451 GHz in Config 1), because `fc` depends only on `(m, n)`, not on the family. Every TE(m,n) with m, n >= 1 has a TM twin. The program lists these under "identical cutoff".

4. **A square guide adds extra degeneracy.** When `a = b`, swapping `m` and `n` changes nothing, so TE01 and TE10 are identical (Config 2), and some groups have four members: TE12, TE21, TM12, TM21 all share 16.7589 GHz.

5. **vp is always larger than c, and vg is always smaller than c.**
   For example TE10 in Config 1: `vp = 3.3333 x 10^8`, `vg = 2.6963 x 10^8`, and `vp x vg = 8.988 x 10^16 = c^2`. This held for every propagating mode.
   Phase velocity above c does not break relativity, because energy and information travel at the group velocity.

6. **The closer f is to fc, the stranger the mode behaves.** In Config 1, TE01 has the highest cutoff (14.7536 GHz) just under f = 15 GHz. Compared with TE10 it has:

   | | TE10 (fc = 6.5571) | TE01 (fc = 14.7536) |
   |---|---|---|
   | beta | 282.75 rad/m | 56.75 rad/m |
   | vp | 3.3333 x 10^8 m/s | 16.6070 x 10^8 m/s |
   | vg | 2.6963 x 10^8 m/s | 0.5412 x 10^8 m/s |
   | Z_TE | 418.87 ohm | 2086.90 ohm |

   So near cutoff: `beta` drops, `vp` rises, `vg` drops, and TE impedance rises.

7. **TE and TM impedances move in opposite directions.** Z_TE grows as `fc` approaches `f` (418.87, 776.10 and 2086.90 ohm for TE10, TE20, TE01). Z_TM falls: in Config 2, TM11 has Z_TM = 282.21 ohm, and in Config 1 at 20 GHz, TM21 (closest to cutoff) has only 60.59 ohm against 222.35 ohm for TM11.

8. **Raising the frequency switches on more modes.** In Config 1, using menu option 4 at 20 GHz gives **8** propagating modes instead of 3 at 15 GHz.

9. **Single-mode operation exists for a standard guide.** For `a = 22.86 mm, b = 10.16 mm` the next mode after TE10 is TE20 at 13.1143 GHz (exactly twice 6.5571 GHz). So between **6.5571 and 13.1143 GHz** only TE10 propagates. A separate run at 10 GHz confirms it: 1 of 24 modes propagates (TE10: beta = 158.24 rad/m, vp = 3.9707 x 10^8 m/s, vg = 2.2635 x 10^8 m/s, Z_TE = 498.97 ohm).

10. **The search menu agrees with the tables.** "Below 15 GHz" returns exactly the three propagating modes of Config 1. "Between 10 and 20 GHz" returns TE20, TE01, TE11, TM11, TE30, TE21 and TM21, all in sorted order, because binary search relies on the list being sorted.

---

## 11. Conclusions

1. The program correctly generates **24 distinct modes** for `m_max = n_max = 3` (15 TE + 9 TM) with no duplicates, using one `struct Mode` per mode stored in a `std::vector`.
2. **Merge sort** orders the modes by cutoff in **O(N log N)** time in every case, and the sorted order makes the dominant mode, the first five modes and identical-cutoff groups easy to extract in a single pass.
3. A mode propagates only when `f > fc`. Below that it is **Evanescent**, and exactly at `fc` it is **At cutoff**.
4. For propagating modes, the results satisfy the theory: `vp > c`, `vg < c`, `vp x vg = c^2`.
5. Mode behaviour depends strongly on the distance from cutoff. Near cutoff the phase velocity grows, the group velocity shrinks, TE impedance rises and TM impedance falls. The mode with the **highest cutoff among propagating modes** always has the highest `vp` and the lowest `vg`.
6. A guide with `a = 2b` has a wide **single-mode band** (here 6.5571 to 13.1143 GHz), which is why it is the standard shape for practical use. A square guide has two dominant modes with the same cutoff (TE10 and TE01), so a single clean polarisation cannot be guaranteed.
7. **Linear search** finds a mode by name in O(N). **Binary search** on the sorted cutoffs answers "below a frequency" and "within a range" questions in O(log N). Because the program re-analyses a copy of the list for new frequencies, the original data stays intact.

---

## 12. Requirement checklist

| Task | Requirement | Where it is met |
|---|---|---|
| **A** | Accept `a`, `b`, `f`, `m_max`, `n_max` | `main()`, Section 8, screenshots 1a and 2a |
| A | Generate valid TE and TM modes, no duplicates | `generate()`, Section 4.1 |
| A | Consistent names (TE10, TM11) | `Mode::name()` |
| A | One record per mode, stored in a vector | `struct Mode`, `std::vector<Mode>`, Section 3 |
| **B** | Cutoff frequency of every mode | `generate()`, Section 2 |
| B | Dominant mode | `printRanking()`, screenshots 1b and 2b |
| B | First five modes | `printRanking()`, screenshots 1b and 2b |
| B | Identical or nearly identical cutoffs (within 1 MHz) | `printRanking()`, screenshots 1b and 2b |
| B | Sorting algorithm | `mergeSort()`, Section 4.2 |
| B | Time complexity explained | Section 6 |
| **C** | Phase constant, phase velocity, group velocity | `analyse()`, screenshots 1c and 2c |
| C | TE and TM wave impedance | `analyse()`, columns `Z_TE` and `Z_TM` |
| C | Parameters stored in structured records | fields of `struct Mode` |
| C | Search for modes that propagate at a given frequency | menu option 4 (screenshots 1e and 2d), plus status in table B |
| C | Count propagating modes | `printPropagationSummary()` |
| C | "Evanescent" shown below cutoff | `statusText()`, table B |
| C | Highest vp and lowest vg | `printPropagationSummary()` |
| **D** | Search a particular mode | menu option 1 (linear search) |
| D | Modes with cutoff below a frequency | menu option 2 (binary search) |
| D | Modes with cutoff inside a range | menu option 3 (binary search) |
| **E** | List of modes, sorted table, dominant and first five, status, parameters | sections A, B, C of the output |
