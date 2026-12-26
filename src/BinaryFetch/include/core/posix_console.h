// posix_console.h — Linux stand-ins for the few Win32 console calls that
// main.cpp's GIF/video viewer uses, plus shared terminal helpers.
#pragma once
#ifndef _WIN32
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include <poll.h>
#include <chrono>
#include <thread>
#include <string>
#include <cstdlib>
#include <vector>
#include <algorithm>
#include "PixelEncoders.h"

using HANDLE = int;
using DWORD = unsigned long;
using ULONGLONG = unsigned long long;
struct CONSOLE_SCREEN_BUFFER_INFO {
    struct { int Top = 0, Bottom = 0, Left = 0, Right = 0; } srWindow;
    struct { int Y = 0; } dwCursorPosition;   // assumes the cursor is on the last row
};

constexpr int STD_INPUT_HANDLE = STDIN_FILENO;
constexpr int STD_OUTPUT_HANDLE = STDOUT_FILENO;
constexpr DWORD ENABLE_VIRTUAL_TERMINAL_INPUT = 0x0200;
constexpr DWORD WAIT_OBJECT_0 = 0;

inline HANDLE GetStdHandle(int fd) { return fd; }
inline termios& savedTermios() { static termios t{}; return t; }

inline bool GetConsoleMode(HANDLE h, DWORD* mode) {
    *mode = 0;
    return tcgetattr(h, &savedTermios()) == 0;
}
// VT input = raw-ish mode (no echo, no line buffering); anything else restores.
inline void SetConsoleMode(HANDLE h, DWORD mode) {
    termios t = savedTermios();
    if (mode == ENABLE_VIRTUAL_TERMINAL_INPUT) {
        t.c_lflag &= ~(ICANON | ECHO | ISIG);
        t.c_cc[VMIN] = 0;
        t.c_cc[VTIME] = 0;
    }
    tcsetattr(h, TCSANOW, &t);
}
inline void FlushConsoleInputBuffer(HANDLE h) { tcflush(h, TCIFLUSH); }

inline bool GetConsoleScreenBufferInfo(HANDLE h, CONSOLE_SCREEN_BUFFER_INFO* out) {
    winsize w{};
    if (ioctl(h, TIOCGWINSZ, &w) != 0 || w.ws_row == 0) return false;
    out->srWindow.Bottom = w.ws_row - 1;
    out->srWindow.Right = w.ws_col - 1;
    out->dwCursorPosition.Y = w.ws_row - 1;
    return true;
}
inline ULONGLONG GetTickCount64() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
inline void Sleep(DWORD ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

inline DWORD WaitForSingleObject(HANDLE h, DWORD ms) {
    pollfd p{h, POLLIN, 0};
    return poll(&p, 1, (int)ms) > 0 ? WAIT_OBJECT_0 : 1;
}
inline bool drainConsoleInput(HANDLE h, std::string& out) {
    out.clear();
    char buf[256];
    ssize_t n = read(h, buf, sizeof(buf));
    if (n <= 0) return false;
    out.assign(buf, (size_t)n);
    return true;
}

// ---- helpers shared by Image.cpp / Gif.cpp / Video.cpp ----

// Cell size in pixels. JSON override wins, then the terminal, then 10x20.
inline void terminalCellSize(int overrideW, int overrideH, int& cw, int& ch) {
    cw = 10; ch = 20;
    winsize w{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_col && w.ws_row && w.ws_xpixel && w.ws_ypixel) {
        cw = w.ws_xpixel / w.ws_col;
        ch = w.ws_ypixel / w.ws_row;
    }
    if (overrideW > 0) cw = overrideW;
    if (overrideH > 0) ch = overrideH;
    if (cw < 1) cw = 10;
    if (ch < 1) ch = 20;
}
inline std::string expandHome(const std::string& p) {
    const char* home = std::getenv("HOME");
    if (home && p.rfind("~/", 0) == 0) return home + p.substr(1);
    return p;
}

// Area-average RGBA resize
inline std::vector<unsigned char> scaleRgba(const unsigned char* src, int w, int h, int nw, int nh) {
    std::vector<unsigned char> dst((size_t)nw * nh * 4);
    for (int y = 0; y < nh; ++y) {
        int y0 = (int)((long long)y * h / nh), y1 = std::max(y0 + 1, (int)((long long)(y + 1) * h / nh));
        for (int x = 0; x < nw; ++x) {
            int x0 = (int)((long long)x * w / nw), x1 = std::max(x0 + 1, (int)((long long)(x + 1) * w / nw));
            unsigned long long sum[4] = {0, 0, 0, 0};
            for (int sy = y0; sy < y1; ++sy)
                for (int sx = x0; sx < x1; ++sx)
                    for (int c = 0; c < 4; ++c) sum[c] += src[((size_t)sy * w + sx) * 4 + c];
            unsigned long long n = (unsigned long long)(y1 - y0) * (x1 - x0);
            for (int c = 0; c < 4; ++c) dst[((size_t)y * nw + x) * 4 + c] = (unsigned char)(sum[c] / n);
        }
    }
    return dst;
}

// Picks the pixel size to encode and the cells it covers. Half-block draws
// one character per pixel column and per two pixel rows.
inline void fitToCells(GraphicsProtocol pr, int cellW, int cellH, int& w, int& h, int& cols, int& rows) {
    cols = (w + cellW - 1) / cellW;
    rows = (h + cellH - 1) / cellH;
    if (pr == GraphicsProtocol::HalfBlock) { w = cols; h = rows * 2; }
}
#endif
