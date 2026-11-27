// ============================================================================
//  Rectangular Waveguide Mode Analyser -- simple Win32 GUI
//
//  Plain Windows controls (labels, edit boxes, one button, a list view).
//  Same calculations as waveguide.cpp: TE/TM cutoff, status at f,
//  beta, vp, vg and the TE/TM wave impedance.
//
//  Build:
//    g++ -std=c++11 waveguide_gui.cpp -o waveguide_gui.exe -mwindows -lcomctl32
// ============================================================================
#define _WIN32_IE 0x0500
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

// ---------------------------- Physical constants ----------------------------
static const double C_LIGHT = 299792458.0;   // speed of light      (m/s)
static const double ETA     = 376.730313;     // free-space impedance (ohm)
static const double PI      = 3.141592653589793;

enum { EVANESCENT = 0, AT_CUTOFF = 1, PROPAGATING = 2 };

struct Mode {
    std::string family;   // "TE" or "TM"
    int m, n;
    double fc;            // cutoff frequency (Hz)
    int status;
    double beta, vp, vg, z;
};

// --------------------------------- Analysis ---------------------------------
static std::string modeName(const Mode& md) {
    char buf[32];
    if (md.m < 10 && md.n < 10)
        sprintf(buf, "%s%d%d", md.family.c_str(), md.m, md.n);
    else
        sprintf(buf, "%s(%d,%d)", md.family.c_str(), md.m, md.n);
    return buf;
}

static bool precedes(const Mode& a, const Mode& b) {
    if (a.fc != b.fc) return a.fc < b.fc;
    if (a.family != b.family) return a.family < b.family;
    if (a.m != b.m) return a.m < b.m;
    return a.n < b.n;
}

static std::vector<Mode> generate(double a, double b, int maxM, int maxN) {
    std::vector<Mode> modes;
    for (int m = 0; m <= maxM; ++m) {
        for (int n = 0; n <= maxN; ++n) {
            const double fc = (C_LIGHT / 2) * std::sqrt((m / a) * (m / a) +
                                                        (n / b) * (n / b));
            if (m || n) { Mode md; md.family = "TE"; md.m = m; md.n = n; md.fc = fc;
                          md.status = EVANESCENT; md.beta = md.vp = md.vg = md.z = 0;
                          modes.push_back(md); }
            if (m && n) { Mode md; md.family = "TM"; md.m = m; md.n = n; md.fc = fc;
                          md.status = EVANESCENT; md.beta = md.vp = md.vg = md.z = 0;
                          modes.push_back(md); }
        }
    }
    return modes;
}

static void analyse(Mode& md, double f) {
    md.status = EVANESCENT;
    md.beta = md.vp = md.vg = md.z = 0;
    const double ratio = md.fc / f;
    if (std::fabs(f - md.fc) <= 1e-12 * std::max(f, md.fc)) {
        md.status = AT_CUTOFF;
    } else if (f > md.fc) {
        const double s = std::sqrt(1.0 - ratio * ratio);
        md.status = PROPAGATING;
        md.beta = (2 * PI * f / C_LIGHT) * s;
        md.vp   = C_LIGHT / s;
        md.vg   = C_LIGHT * s;
        md.z    = (md.family == "TE") ? ETA / s : ETA * s;
    }
}

// --------------------------------- GUI state --------------------------------
static HWND g_a, g_b, g_f, g_m, g_n, g_list, g_summary;
static HFONT g_font;
static std::vector<Mode> g_modes;

enum { ID_A = 100, ID_B, ID_F, ID_M, ID_N, ID_RUN = 200 };

static HWND makeLabel(HWND parent, const char* text, int x, int y, int w) {
    HWND h = CreateWindowA("STATIC", text, WS_CHILD | WS_VISIBLE,
                           x, y, w, 18, parent, 0, 0, 0);
    SendMessage(h, WM_SETFONT, (WPARAM)g_font, TRUE);
    return h;
}

static HWND makeEdit(HWND parent, int id, const char* text, int x, int y, int w) {
    HWND h = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", text,
                             WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                             x, y, w, 22, parent, (HMENU)(INT_PTR)id, 0, 0);
    SendMessage(h, WM_SETFONT, (WPARAM)g_font, TRUE);
    return h;
}

static void addColumn(HWND list, int index, const char* text, int width) {
    LVCOLUMNA col;
    ZeroMemory(&col, sizeof(col));
    col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    col.pszText = const_cast<char*>(text);
    col.cx = width;
    col.iSubItem = index;
    SendMessage(list, LVM_INSERTCOLUMNA, index, (LPARAM)&col);
}

static void addRow(HWND list, int row, const std::string cells[], int count) {
    LVITEMA item;
    ZeroMemory(&item, sizeof(item));
    item.mask = LVIF_TEXT;
    item.iItem = row;
    item.iSubItem = 0;
    item.pszText = const_cast<char*>(cells[0].c_str());
    SendMessage(list, LVM_INSERTITEMA, 0, (LPARAM)&item);
    for (int i = 1; i < count; ++i) {
        LVITEMA sub;
        ZeroMemory(&sub, sizeof(sub));
        sub.iSubItem = i;
        sub.pszText = const_cast<char*>(cells[i].c_str());
        SendMessage(list, LVM_SETITEMTEXTA, row, (LPARAM)&sub);
    }
}

static bool readNumber(HWND box, double& value) {
    char text[64];
    GetWindowTextA(box, text, sizeof(text));
    char* end = 0;
    value = strtod(text, &end);
    if (end == text) return false;
    while (*end == ' ' || *end == '\t') ++end;
    return *end == 0 && value == value;   // no junk, not NaN
}

static void runAnalysis(HWND hwnd) {
    double a = 0, b = 0, f = 0, mValue = 0, nValue = 0;
    if (!readNumber(g_a, a) || !readNumber(g_b, b) || !readNumber(g_f, f) ||
        !readNumber(g_m, mValue) || !readNumber(g_n, nValue)) {
        MessageBoxA(hwnd, "Please enter five numbers.", "Input", MB_ICONWARNING);
        return;
    }
    const int maxM = (int)mValue, maxN = (int)nValue;
    if (!(a >= b && b > 0 && f > 0) || mValue != maxM || nValue != maxN ||
        maxM < 0 || maxM > 100 || maxN < 0 || maxN > 100) {
        MessageBoxA(hwnd, "Need a >= b > 0, f > 0 and whole limits from 0 to 100.",
                    "Input", MB_ICONWARNING);
        return;
    }

    g_modes = generate(a / 1000.0, b / 1000.0, maxM, maxN);   // mm -> m
    std::sort(g_modes.begin(), g_modes.end(), precedes);
    for (size_t i = 0; i < g_modes.size(); ++i) analyse(g_modes[i], f * 1e9);

    SendMessage(g_list, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(g_list);

    int te = 0, tm = 0, alive = 0;
    double highestCutoff = 0;
    for (size_t i = 0; i < g_modes.size(); ++i) {
        const Mode& md = g_modes[i];
        if (md.family == "TE") ++te; else ++tm;
        if (md.status == PROPAGATING) { ++alive; highestCutoff = md.fc; }

        char fc[32], beta[32], vp[32], vg[32], z[32];
        sprintf(fc, "%.4f", md.fc / 1e9);
        sprintf(beta, "%.2f", md.beta);
        sprintf(vp, "%.4f", md.vp / 1e8);
        sprintf(vg, "%.4f", md.vg / 1e8);
        sprintf(z, "%.2f", md.z);

        const char* status = md.status == PROPAGATING ? "Propagating"
                           : md.status == AT_CUTOFF   ? "At cutoff"
                                                      : "Evanescent";
        std::string cells[8];
        cells[0] = modeName(md);
        cells[1] = fc;
        cells[2] = status;
        cells[3] = md.status == PROPAGATING ? beta : "";
        cells[4] = md.status == PROPAGATING ? vp : "";
        cells[5] = md.status == PROPAGATING ? vg : "";
        cells[6] = (md.status == PROPAGATING && md.family == "TE") ? z : "";
        cells[7] = (md.status == PROPAGATING && md.family == "TM") ? z : "";
        addRow(g_list, (int)i, cells, 8);
    }
    SendMessage(g_list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_list, 0, TRUE);

    // Summary line under the table.
    std::string summary;
    char line[512];
    if (g_modes.empty()) {
        summary = "No valid modes for these limits.";
    } else {
        const Mode& first = g_modes[0];
        std::string dominant = modeName(first);
        for (size_t i = 1; i < g_modes.size(); ++i)
            if (g_modes[i].fc == first.fc) dominant += ", " + modeName(g_modes[i]);

        std::string slowest;
        for (size_t i = 0; i < g_modes.size(); ++i)
            if (g_modes[i].status == PROPAGATING && g_modes[i].fc == highestCutoff)
                slowest += (slowest.empty() ? "" : ", ") + modeName(g_modes[i]);

        sprintf(line, "%d modes (%d TE, %d TM) sorted by cutoff.   Dominant: %s (%.4f GHz).\r\n"
                      "%d of %d propagate at %g GHz.   Highest vp / lowest vg: %s",
                (int)g_modes.size(), te, tm, dominant.c_str(), first.fc / 1e9,
                alive, (int)g_modes.size(), f, slowest.empty() ? "-" : slowest.c_str());
        summary = line;
    }
    SetWindowTextA(g_summary, summary.c_str());
}

// ---------------------------------- Window ----------------------------------
static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        HDC screen = GetDC(0);
        const int dpi = GetDeviceCaps(screen, LOGPIXELSX);
        ReleaseDC(0, screen);
        const int scale = (dpi * 100) / 96;

        NONCLIENTMETRICSA metrics;
        metrics.cbSize = sizeof(metrics);
        SystemParametersInfoA(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0);
        metrics.lfMessageFont.lfHeight = -MulDiv(9, dpi, 72);
        g_font = CreateFontIndirectA(&metrics.lfMessageFont);

        const int rowY = 10;
        makeLabel(hwnd, "a (mm)",   12, rowY + 3, 50);
        makeLabel(hwnd, "b (mm)",  148, rowY + 3, 50);
        makeLabel(hwnd, "f (GHz)", 284, rowY + 3, 54);
        makeLabel(hwnd, "m max",   402, rowY + 3, 46);
        makeLabel(hwnd, "n max",   512, rowY + 3, 46);

        g_a = makeEdit(hwnd, ID_A, "22.86", 62,  rowY, 76);
        g_b = makeEdit(hwnd, ID_B, "10.16", 198, rowY, 76);
        g_f = makeEdit(hwnd, ID_F, "15",    340, rowY, 54);
        g_m = makeEdit(hwnd, ID_M, "3",     450, rowY, 54);
        g_n = makeEdit(hwnd, ID_N, "3",     560, rowY, 54);

        HWND run = CreateWindowExA(0, "BUTTON", "Analyse",
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                   636, rowY - 2, 92, 26, hwnd, (HMENU)ID_RUN, 0, 0);
        SendMessage(run, WM_SETFONT, (WPARAM)g_font, TRUE);

        g_list = CreateWindowExA(WS_EX_CLIENTEDGE, WC_LISTVIEWA,
                                 "",
                                 WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL |
                                 LVS_SHOWSELALWAYS,
                                 12, 48, 700, 380, hwnd, 0, 0, 0);
        SendMessage(g_list, WM_SETFONT, (WPARAM)g_font, TRUE);
        SendMessage(g_list, LVM_SETEXTENDEDLISTVIEWSTYLE,
                    LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES,
                    LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

        addColumn(g_list, 0, "Mode", 78);
        addColumn(g_list, 1, "fc (GHz)", 88);
        addColumn(g_list, 2, "Status", 96);
        addColumn(g_list, 3, "beta (rad/m)", 104);
        addColumn(g_list, 4, "vp (1e8 m/s)", 104);
        addColumn(g_list, 5, "vg (1e8 m/s)", 104);
        addColumn(g_list, 6, "Z_TE (ohm)", 96);
        addColumn(g_list, 7, "Z_TM (ohm)", 96);

        g_summary = CreateWindowExA(0, "STATIC", "", WS_CHILD | WS_VISIBLE,
                                    12, 440, 700, 50, hwnd, 0, 0, 0);
        SendMessage(g_summary, WM_SETFONT, (WPARAM)g_font, TRUE);

        (void)scale;
        PostMessageA(hwnd, WM_APP + 1, 0, 0);   // first analysis once shown
        return 0;
    }
    case WM_APP + 1:
        runAnalysis(hwnd);
        return 0;
    case WM_SIZE: {
        const int w = LOWORD(lp), h = HIWORD(lp);
        if (g_list) MoveWindow(g_list, 12, 48, w - 24, h - 48 - 74, TRUE);
        if (g_summary) MoveWindow(g_summary, 12, h - 66, w - 24, 50, TRUE);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == ID_RUN) { runAnalysis(hwnd); return 0; }
        break;
    case WM_GETMINMAXINFO: {
        MINMAXINFO* info = (MINMAXINFO*)lp;
        info->ptMinTrackSize.x = 780;
        info->ptMinTrackSize.y = 480;
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show) {
    INITCOMMONCONTROLSEX controls;
    controls.dwSize = sizeof(controls);
    controls.dwICC = ICC_LISTVIEW_CLASSES;
    InitCommonControlsEx(&controls);

    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "WaveguideAnalyser";
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(WS_EX_CONTROLPARENT, "WaveguideAnalyser",
                                "Rectangular Waveguide Mode Analyser",
                                WS_OVERLAPPEDWINDOW,
                                CW_USEDEFAULT, CW_USEDEFAULT, 940, 600,
                                0, 0, instance, 0);
    if (!hwnd) return 1;

    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, 0, 0, 0) > 0) {
        if (!IsDialogMessageA(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    return (int)msg.wParam;
}
