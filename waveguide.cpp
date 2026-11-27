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
