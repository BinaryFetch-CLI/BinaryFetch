

//Welcome to BinaryFetch entry point (main.cpp) 

#include <iostream>       // Standard input/output stream (cin, cout) 
#include <iomanip>        // Formatting utilities (setw, precision, setfill) 
#include <vector>         // Dynamic array container 
#include <functional>     // Function objects and wrappers (function) 
#include <sstream>        // String stream operations for parsing/conversion 
#include <fstream>        // File stream operations (reading/writing files) 
#include <string>         // Standard string class and methods 
#include <regex>          // Regular expressions for pattern matching 
#include <algorithm>



#ifdef _WIN32
     #include <windows.h>      // Core Windows API functions (handles, processes) 
     #include <shlobj.h>       // Shell object functions (folder paths, UI) 
     #include <direct.h>       // Directory and file handling functions (_mkdir, _chdir) 
     #include <comdef.h>       // Native C++ compiler COM support 
     #include <Wbemidl.h>      // WMI (Windows Management Instrumentation) interfaces 
#endif 

// ASCII Art,image & gif functionality
#include "AsciiArt.h" 
#include "core/config_management.h"
#include "Image.h"  
#include "Gif.h"
#include "Video.h"#include "Video.h"
#ifndef _WIN32
bool ffmpegAvailable();   // Linux/core/Video.cpp
#endif

// ------------------ Full System Info Modules ------------------
#include "OSInfo.h"             // OS name, version, build info
#include "CPUInfo.h"            // CPU model, threads, cores, base/boost clocks
#include "MemoryInfo.h"         // RAM capacity, usage, speed, type
#include "GPUInfo.h"            // GPU model and basic information
#include "StorageInfo.h"        // Disk drives, partitions, used/free space
#include "NetworkInfo.h"        // Active network adapters, IP, speeds
#include "DetailedGPUInfo.h"    // Deep GPU details: VRAM usage, clocks, temps
#include "PerformanceInfo.h"    // CPU load, RAM load, GPU usage
#include "UserInfo.h"           // Username, PC name, domain
#include "SystemInfo.h"         // Motherboard, BIOS, system manufacturer
#include "DisplayInfo.h"        // Monitor resolution, refresh rate, scaling
#include "ExtraInfo.h"          // Additional misc system data



// ------------------ Compact Mode Output Modules ------------------
#include "CompactAudio.h"       // Audio device summary for compact mode
#include "CompactOS.h"          // Lightweight OS summary
#include "CompactCPU.h"         // Lightweight CPU summary
#include "CompactMemory.h"      // Lightweight RAM summary
#include "CompactScreen.h"      // Lightweight screen resolution summary
#include "CompactSystem.h"      // Lightweight motherboard/system summary
#include "CompactGPU.h"         // Lightweight GPU summary
#include "CompactPerformance.h" // Lightweight performance stats
#include "CompactUser.h"        // Lightweight user info
#include "CompactNetwork.h"     // Lightweight network info
#include "compact_disk_info.h"  // Lightweight storage/disk info (compact mode)
#include "TimeInfo.h"           //returns current time info (second, minute, hour, day, week, month, year, leap year, etc)



#include "nlohmann/json.hpp" 
using json = nlohmann::json;
using namespace std;




// Builds a customizable performance bar using the metric's JSON settings.
std::string makeVisualizer(float percentage, const ConfigManager& config,
                           const std::string& module, const std::string& field)
{
    const std::string path = "fields." + field + ".visualizer.";

    if (!config.getNestedBool(module, path + "enabled", false))
        return "";

    int width = config.getNestedInt(module, path + "width", 0);

    std::string filled = config.getNestedString(module, path + "filled", "");
    std::string empty  = config.getNestedString(module, path + "empty", "");
    std::string left   = config.getNestedString(module, path + "left", "");
    std::string right  = config.getNestedString(module, path + "right", "");

    std::string filledColor = config.getNestedColor(module, path + "filled_color", "white");
    std::string emptyColor  = config.getNestedColor(module, path + "empty_color", "white");
    std::string leftColor   = config.getNestedColor(module, path + "left_color", "white");
    std::string rightColor  = config.getNestedColor(module, path + "right_color", "white");

    if (width <= 0 || filled.empty() || empty.empty())
        return "";

    percentage = std::clamp(percentage, 0.0f, 100.0f);

    int filledCount = static_cast<int>((percentage / 100.0f) * width);
    int emptyCount = width - filledCount;

    std::string result = leftColor + left;

    result += filledColor;

    for (int i = 0; i < filledCount; ++i)
        result += filled;

    result += emptyColor;

    for (int i = 0; i < emptyCount; ++i)
        result += empty;

    result += rightColor + right;

    return result + config.getResetColor();
}




// Runs field lambdas from `fields` in the order specified by `order`.
// Each entry in `order` is either:
//   - a field key, matched literally against `fields` (no trimming),
//   - or an entry made up entirely of whitespace, which is treated as
//     a literal spacer and appended to `ss` as-is, with no field lookup.
//
// Inter-field spacing is controlled by adding explicit spacer entries,
// e.g.:
//   ["time", " ", "date", " ", "week", " ", "leap_year"]
// Field names themselves are no longer allowed to carry trailing
// spaces for spacing purposes (the old "name " convention is removed);
// a field key must match a registered field name exactly.
void runOrderedFields(const std::vector<std::string>& order,
                       const std::map<std::string, std::function<void()>>& fields,
                       std::ostringstream& ss)
{
    for (const auto& rawKey : order) {
        // Entirely whitespace (or empty) -> literal spacer, not a field.
        if (rawKey.find_first_not_of(' ') == std::string::npos) {
            ss << rawKey;
            continue;
        }

        auto it = fields.find(rawKey);
        if (it != fields.end()) {
            it->second();
        }
#ifdef _DEBUG
        else {
            std::cerr << "Warning: order entry '" << rawKey
                       << "' does not match any registered field.\n";
        }
#endif
    }
}



enum class ArtMode { ASCII, IMAGE, GIF, VIDEO, NONE };

class LivePrinter {
public:
    LivePrinter(const AsciiArt& artRef, const TerminalImage& imageRef,
                const TerminalGif& gifRef, ArtMode m)
        : art(artRef), image(imageRef), gif(gifRef), mode(m), index(0),
          imageDrawn(false), gifFrame0Drawn(false) {}

    // Rows printed so far — used by main() after finish() to compute
    // how far the final cursor position is from the top of the art
    // block, so the GIF animation loop can hop back up to it.
    int getCursorRow() const { return index; }

    void push(const std::string& infoLine) {
        printAndPad();
        if (!infoLine.empty()) std::cout << infoLine;
        std::cout << "\033[K" << '\n';
        index++;
    }

    void pushBlank() {
        printAndPad();
        std::cout << "\033[K" << '\n';
        index++;
    }

    void finish() {
        int h = artHeight();
        while (index < h) {
            printAndPad();
            std::cout << "\033[K" << '\n';
            index++;
        }
        if (mode == ArtMode::IMAGE) drawImageIfDue();      // safety net if info was shorter than the art
        else if (mode == ArtMode::GIF) drawGifFrame0IfDue(); // same safety net, GIF's first frame
    }

private:
    const AsciiArt& art;
    const TerminalImage& image;
    const TerminalGif& gif;
    ArtMode mode;
    int index;
    bool imageDrawn;
    bool gifFrame0Drawn;

    int artHeight() const {
        switch (mode) {
            case ArtMode::ASCII: return art.getPaddingUp() + art.getHeight();
            case ArtMode::IMAGE: return image.getPaddingUp() + image.getRowSpan();
            case ArtMode::GIF:   return gif.getPaddingUp() + gif.getRowSpan();
            default: return 0;
        }
    }

    void printAndPad() {
        if (mode == ArtMode::ASCII) printAsciiAndPad();
        else if (mode == ArtMode::IMAGE) printImageAndPad();
        else if (mode == ArtMode::GIF) printGifAndPad();
    }

    void printAsciiAndPad() {
        int upPad = art.getPaddingUp();
        if (index < upPad) return;

        int artIndex = index - upPad;
        if (art.getPaddingLeft() > 0) std::cout << std::string(art.getPaddingLeft(), ' ');
        int artH = art.getHeight();
        int maxW = art.getMaxWidth();
        int spacing = art.getSpacing();
        if (artIndex < artH) {
            std::cout << art.getLine(artIndex);
            int curW = art.getLineWidth(artIndex);
            if (curW < maxW) std::cout << std::string(maxW - curW, ' ');
        } else if (maxW > 0) {
            std::cout << std::string(maxW, ' ');
        }
        if (art.getPaddingRight() > 0) std::cout << std::string(art.getPaddingRight(), ' ');
        if (spacing > 0) std::cout << std::string(spacing, ' ');
    }

     // Same mechanism as ASCII in every respect except one: no `spacing`
    // term is added on top of the image's own width. ASCII adds a couple
    // of spaces past `maxWidth` for aesthetic separation, because art is
    // drawn from ordinary characters and its right edge is a glyph, not a
    // boundary. An image is different: it is rasterised to an exact pixel
    // width, and — because TerminalImage has already cropped away the
    // transparent margins — its right edge IS the visible boundary. Any
    // spacing added here would appear as unexplained gap between the
    // image and the info column, with nothing on screen to justify it.
    // So the reserved column width is exactly:
    //
    //     paddingLeft + colSpan + paddingRight
    //
    // With all three set to 0 in JSON, the info column begins at the very
    // next terminal cell after the image's rightmost visible pixel.
    //
    // Unlike printAsciiAndPad(), this function does NOT return early while
    // index < upPad. padding_up only controls when the image itself gets
    // drawn — it pushes the picture down `upPad` rows before the block
    // starts — it must never affect where the info column starts
    // horizontally. gapWidth is the reserved column width for every row
    // of the render, from line 0 onward, whether that row sits above the
    // image, beside it, or below it. Returning early here used to skip
    // printing the gap for the first `upPad` lines, leaving the header
    // and top info lines flush against column 0 while every line after
    // the image block was indented by gapWidth — a ragged left edge any
    // time padding_up > 0.
    //
    // The image itself genuinely can't be threaded into the same
    // character-by-character stream — a Sixel blob is one indivisible
    // unit to the terminal's parser — so there's exactly one unavoidable
    // departure from "just print forward": once the block we reserved is
    // complete, hop up by image.getRowSpan() rows (a number WE already
    // know, never queried from the terminal), draw into the space we just
    // cleared, then hop back down by that same exact number. Two matched
    // relative moves, nothing remembered or restored — that's the piece
    // that was actually breaking (DECSC/DECRC save-and-restore doesn't
    // reliably survive a large Sixel write on this terminal).
    void printImageAndPad() {
        int upPad    = image.getPaddingUp();
        int rows     = image.getRowSpan();
        int gapEnd   = upPad + rows;
        int gapWidth = image.getPaddingLeft() + image.getColSpan()
                     + image.getPaddingRight();

        if (index >= gapEnd) {
            // First call past the block triggers the actual Sixel draw.
            drawImageIfDue();
            // Fall through — we still reserve the column on every line
            // after the block, exactly like the ASCII path reserves
            // maxWidth spaces past the last art row. This is what keeps
            // the info column pinned at the same X for the whole render.
        }

        if (gapWidth > 0) std::cout << std::string(gapWidth, ' ');
    }

    void drawImageIfDue() {
        if (imageDrawn || !image.isLoaded()) return;
        imageDrawn = true;

        int rows = image.getRowSpan();
        if (rows <= 0) return;

        // We are currently at the bottom-left of the reserved block, i.e. the
        // row where the *next* info line will be printed. Save that position
        // now — before any Sixel bytes have been written — so it's guaranteed
        // to be a sane, trustworthy cursor location.
        std::cout << "\0337";                            // DECSC: save cursor

        // Hop up to the top of the block and draw the Sixel there.
        std::cout << "\033[" << rows << "A" << '\r';
        int leftPad = image.getPaddingLeft();
        if (leftPad > 0) std::cout << std::string(leftPad, ' ');
        image.draw();                                    // raw Sixel payload

        // Restore cursor with DECRC. This is the crucial change: we do NOT
        // use a relative "down rows" move here. A Sixel payload is opaque to
        // the terminal's cursor tracker (ConPTY may count its printable bytes
        // as text and drift), so any relative move after the Sixel goes to
        // the wrong row. DECRC unconditionally snaps us back to the exact
        // position we saved, which is the one place we know is correct.
        std::cout << "\0338";                            // DECRC: restore cursor
        std::cout.flush();
    }

    // Identical layout mechanics to printImageAndPad() — same gap-width
    // reasoning applies (GIF frames are rasterized to an exact pixel
    // width, so no extra spacing term beyond padding/colSpan).
    void printGifAndPad() {
        int upPad    = gif.getPaddingUp();
        int rows     = gif.getRowSpan();
        int gapEnd   = upPad + rows;
        int gapWidth = gif.getPaddingLeft() + gif.getColSpan()
                     + gif.getPaddingRight();

        if (index >= gapEnd) {
            drawGifFrame0IfDue();
        }

        if (gapWidth > 0) std::cout << std::string(gapWidth, ' ');
    }

    // Draws only frame 0 — this is the static placeholder shown while
    // info text prints. The real animation loop (in main(), after
    // finish()) takes over afterwards and redraws subsequent frames
    // at this exact same screen position.
    void drawGifFrame0IfDue() {
        if (gifFrame0Drawn || !gif.isLoaded()) return;
        gifFrame0Drawn = true;

        int rows = gif.getRowSpan();
        if (rows <= 0) return;

        std::cout << "\0337";
        std::cout << "\033[" << rows << "A" << '\r';
        int leftPad = gif.getPaddingLeft();
        if (leftPad > 0) std::cout << std::string(leftPad, ' ');
        gif.drawFrame(0);
        std::cout << "\0338";
        std::cout.flush();
    }
};

#ifndef _WIN32
#include "core/posix_console.h"
#endif
// Reads whatever is waiting in the console input queue WITHOUT ever blocking.
// A console input handle becomes "ready" for any event (resize, focus, mouse),
// not just key presses, and ReadFile() would then block until a real key
// arrives. Reading the event records directly avoids that: non-character
// events are discarded and 'out' simply stays empty.
#ifdef _WIN32
static bool drainConsoleInput(HANDLE hIn, std::string& out) {
    out.clear();
    DWORD avail = 0;
    if (!GetNumberOfConsoleInputEvents(hIn, &avail)) return false;
    if (avail == 0) return true;

    INPUT_RECORD recs[64];
    DWORD got = 0;
    DWORD want = (avail < 64) ? avail : 64;
    if (!ReadConsoleInputW(hIn, recs, want, &got)) return false;

    for (DWORD i = 0; i < got; ++i) {
        if (recs[i].EventType != KEY_EVENT) continue;
        const KEY_EVENT_RECORD& k = recs[i].Event.KeyEvent;
        if (!k.bKeyDown) continue;
        wchar_t wc = k.uChar.UnicodeChar;
        if (wc == 0) continue;

        if (wc < 0x80) {
            out.push_back((char)wc);
        } else {
            char u8[8];
            int len = WideCharToMultiByte(CP_UTF8, 0, &wc, 1, u8, sizeof(u8), nullptr, nullptr);
            if (len > 0) out.append(u8, (size_t)len);
        }
    }
    return true;
}
#endif

// Full-screen viewer: alternate screen (no scrollback), GIF pinned at the
// top-left and always animating, info text scrollable beside it.
// Keys: q / Esc / Ctrl+C = quit, Up/Down, PgUp/PgDn, Home/End, mouse wheel.
static void runGifViewer(const std::string& captured, const TerminalGif& gif,
                         const ConfigManager& config)
{
    // ---- split the captured info output into lines ----
    std::vector<std::string> lines;
    {
        std::istringstream in(captured);
        std::string ln;
        while (std::getline(in, ln)) {
            if (!ln.empty() && ln.back() == '\r') ln.pop_back();
            size_t k;
            while ((k = ln.find("\033[K")) != std::string::npos) ln.erase(k, 3);
            lines.push_back(ln);
        }
        while (!lines.empty() && lines.back().empty()) lines.pop_back();
    }

    // ---- GIF settings (same keys the normal loop uses) ----
    bool loop = config.getNestedBool("art", "Gif.loop", true);
    double speed = 1.0;
    try { speed = std::stod(config.getNestedString("art", "Gif.speed_multiplier", "1.0")); }
    catch (...) { speed = 1.0; }
    if (speed <= 0.0) speed = 1.0;

    int maxFrames = config.getNestedInt("art", "Gif.max_frames", 0);
    size_t frameLimit = (maxFrames > 0 && (size_t)maxFrames < gif.getFrameCount())
                            ? (size_t)maxFrames : gif.getFrameCount();

    int padUp    = gif.getPaddingUp();
    int padLeft  = gif.getPaddingLeft();
    int gapWidth = padLeft + gif.getColSpan() + gif.getPaddingRight();

    // ---- console setup ----
    HANDLE hIn  = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD oldIn = 0;
    bool haveIn = GetConsoleMode(hIn, &oldIn) != 0;
    if (haveIn) SetConsoleMode(hIn, ENABLE_VIRTUAL_TERMINAL_INPUT);
    FlushConsoleInputBuffer(hIn);

    // alt screen, hide cursor, no auto-wrap, mouse wheel reporting (SGR)
    std::cout << "\033[?1049h\033[?25l\033[?7l\033[?1000h\033[?1006h\033[2J";
    std::cout.flush();

    auto countOf = [](const std::string& s, const std::string& pat) {
        long n = 0; size_t p = 0;
        while ((p = s.find(pat, p)) != std::string::npos) { ++n; p += pat.size(); }
        return n;
    };

    int rows = 0, cols = 0;
    long scroll = 0, maxScroll = 0;
    bool dirty = true, quit = false;
    size_t f = 0;
    bool playing = true;

    while (!quit) {
        // window size (handles resize)
        CONSOLE_SCREEN_BUFFER_INFO csbi{};
        if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
            int r = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
            int c = csbi.srWindow.Right - csbi.srWindow.Left + 1;
            if (r != rows || c != cols) {
                rows = r; cols = c; dirty = true;
                std::cout << "\033[2J";
            }
        }
        if (rows <= 0) rows = 24;

        maxScroll = (long)lines.size() - rows;
        if (maxScroll < 0) maxScroll = 0;
        if (scroll > maxScroll) scroll = maxScroll;
        if (scroll < 0) scroll = 0;

        // info text (only redrawn when scrolled/resized)
        if (dirty) {
            for (int row = 0; row < rows; ++row) {
                std::cout << "\033[" << (row + 1) << ';' << (gapWidth + 1) << 'H';
                size_t idx = (size_t)(scroll + row);
                if (idx < lines.size()) std::cout << lines[idx];
                std::cout << "\033[0m\033[K";
            }
            dirty = false;
        }

        // GIF frame, pinned at the top-left
        std::cout << "\033[" << (padUp + 1) << ';' << (padLeft + 1) << 'H';
        gif.drawFrame(f);
        std::cout.flush();

        int delay = playing ? (int)(gif.getFrameDelayMs(f) / speed) : 100;
        if (delay < 1) delay = 1;

        if (playing) {
            ++f;
            if (f >= frameLimit) {
                if (loop) f = 0;
                else { f = frameLimit - 1; playing = false; }
            }
        }

        // wait for the next frame, but wake up immediately on a key press
        ULONGLONG end = GetTickCount64() + (ULONGLONG)delay;
        while (!quit) {
            ULONGLONG now = GetTickCount64();
            if (now >= end) break;
            if (WaitForSingleObject(hIn, (DWORD)(end - now)) != WAIT_OBJECT_0) break;

            std::string in;
            if (!drainConsoleInput(hIn, in)) break;
            if (in.empty()) continue;   // resize/focus/mouse event: ignore, keep waiting

            if (in == "\033" || in.find('q') != std::string::npos ||
                in.find('Q') != std::string::npos || in.find('\x03') != std::string::npos) {
                quit = true; break;
            }

            long target = scroll;
            target += 3 * (countOf(in, "\033[<65;") - countOf(in, "\033[<64;"));
            target += countOf(in, "\033[B") - countOf(in, "\033[A");
            target += (long)rows * (countOf(in, "\033[6~") - countOf(in, "\033[5~"));
            if (in.find("\033[H") != std::string::npos || in.find("\033[1~") != std::string::npos) target = 0;
            if (in.find("\033[F") != std::string::npos || in.find("\033[4~") != std::string::npos) target = maxScroll;
            if (target < 0) target = 0;
            if (target > maxScroll) target = maxScroll;

            if (target != scroll) { scroll = target; dirty = true; break; }
        }
    }

    // ---- restore the normal screen ----
    std::cout << "\033[?1006l\033[?1000l\033[?7h\033[?25h\033[?1049l";
    std::cout.flush();
    if (haveIn) SetConsoleMode(hIn, oldIn);
}

// Same full-screen viewer, but frames are streamed from ffmpeg and
// Sixel-encoded one at a time, paced to the configured fps.
static void runVideoViewer(const std::string& captured, TerminalVideo& video,
                           const ConfigManager& config)
{
    std::vector<std::string> lines;
    {
        std::istringstream in(captured);
        std::string ln;
        while (std::getline(in, ln)) {
            if (!ln.empty() && ln.back() == '\r') ln.pop_back();
            size_t k;
            while ((k = ln.find("\033[K")) != std::string::npos) ln.erase(k, 3);
            lines.push_back(ln);
        }
        while (!lines.empty() && lines.back().empty()) lines.pop_back();
    }

    bool loop = config.getNestedBool("art", "Video.loop", true);
    int padUp    = video.getPaddingUp();
    int padLeft  = video.getPaddingLeft();
    int gapWidth = padLeft + video.getColSpan() + video.getPaddingRight();
    const ULONGLONG frameMs = (ULONGLONG)std::max(1, 1000 / std::max(1, video.getFps()));

    HANDLE hIn  = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD oldIn = 0;
    bool haveIn = GetConsoleMode(hIn, &oldIn) != 0;
    if (haveIn) SetConsoleMode(hIn, ENABLE_VIRTUAL_TERMINAL_INPUT);
    FlushConsoleInputBuffer(hIn);

    std::cout << "\033[?1049h\033[?25l\033[?7l\033[?1000h\033[?1006h\033[2J";
    std::cout.flush();

    auto countOf = [](const std::string& s, const std::string& pat) {
        long n = 0; size_t p = 0;
        while ((p = s.find(pat, p)) != std::string::npos) { ++n; p += pat.size(); }
        return n;
    };

    int rows = 0, cols = 0;
    long scroll = 0, maxScroll = 0;
    bool dirty = true, quit = false;
    bool playing = true, haveFrame = false;
    std::string current;
    ULONGLONG nextTick = GetTickCount64();

    while (!quit) {
#ifndef _WIN32
        if (video.refitIfZoomed()) {
            gapWidth = padLeft + video.getColSpan() + video.getPaddingRight();
            current.clear();
            haveFrame = false;
            playing = true;
            dirty = true;
            nextTick = GetTickCount64();
            if (config.getNestedString("art", "Video.protocol", "sixel") == "kitty")
                std::cout << "\033_Ga=d,d=A,q=2\033\\";
            std::cout << "\033[2J";
        }
#endif
        CONSOLE_SCREEN_BUFFER_INFO csbi{};
        if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
            int r = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
            int c = csbi.srWindow.Right - csbi.srWindow.Left + 1;
            if (r != rows || c != cols) {
                rows = r; cols = c; dirty = true;
                std::cout << "\033[2J";
            }
        }
        if (rows <= 0) rows = 24;

        maxScroll = (long)lines.size() - rows;
        if (maxScroll < 0) maxScroll = 0;
        if (scroll > maxScroll) scroll = maxScroll;
        if (scroll < 0) scroll = 0;

        bool textDrawn = false;
        if (dirty) {
            for (int row = 0; row < rows; ++row) {
                std::cout << "\033[" << (row + 1) << ';' << (gapWidth + 1) << 'H';
                size_t idx = (size_t)(scroll + row);
                if (idx < lines.size()) std::cout << lines[idx];
                std::cout << "\033[0m\033[K";
            }
            dirty = false;
            textDrawn = true;
        }

        // Fetch the next frame only when it is due, so scrolling
        // doesn't speed the video up.
        bool newFrame = false;
        ULONGLONG now = GetTickCount64();
        if (playing && now >= nextTick) {
            if (video.nextFrame(current) ||
                (loop && video.restart() && video.nextFrame(current))) {
                haveFrame = true;
                newFrame = true;
            } else {
                playing = false;   // ended and not looping: hold last frame
            }
            nextTick += frameMs;
            now = GetTickCount64();
            if (nextTick < now) nextTick = now;   // behind: don't catch up
        }

        if (haveFrame && (newFrame || textDrawn)) {
            std::cout << "\033[" << (padUp + 1) << ';' << (padLeft + 1) << 'H';
            std::cout << current;
            std::cout.flush();
        }

        ULONGLONG waitUntil = playing ? nextTick : now + 100;
        while (!quit) {
            now = GetTickCount64();
            if (now >= waitUntil) break;
            if (WaitForSingleObject(hIn, (DWORD)(waitUntil - now)) != WAIT_OBJECT_0) break;

            std::string in;
            if (!drainConsoleInput(hIn, in)) break;
            if (in.empty()) continue;   // resize/focus/mouse event: ignore, keep waiting

            if (in == "\033" || in.find('q') != std::string::npos ||
                in.find('Q') != std::string::npos || in.find('\x03') != std::string::npos) {
                quit = true; break;
            }

            long target = scroll;
            target += 3 * (countOf(in, "\033[<65;") - countOf(in, "\033[<64;"));
            target += countOf(in, "\033[B") - countOf(in, "\033[A");
            target += (long)rows * (countOf(in, "\033[6~") - countOf(in, "\033[5~"));
            if (in.find("\033[H") != std::string::npos || in.find("\033[1~") != std::string::npos) target = 0;
            if (in.find("\033[F") != std::string::npos || in.find("\033[4~") != std::string::npos) target = maxScroll;
            if (target < 0) target = 0;
            if (target > maxScroll) target = maxScroll;

            if (target != scroll) { scroll = target; dirty = true; break; }
        }
    }

    video.close();
    std::cout << "\033[?1006l\033[?1000l\033[?7h\033[?25h\033[?1049l";
    std::cout.flush();
    if (haveIn) SetConsoleMode(hIn, oldIn);
}

// Rows between the top of the visible window and the cursor (-1 if unknown).
static int rowsAboveCursorInViewport() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi{};
    if (!GetConsoleScreenBufferInfo(h, &csbi)) return -1;
    return csbi.dwCursorPosition.Y - csbi.srWindow.Top;
}

static EncodeOptions readEncodeOptions(const ConfigManager& config,
                                       const std::string& block,
                                       SixelMode defaultMode)
{
    EncodeOptions o;
    o.mode = defaultMode;

    std::string pr = config.getNestedString("art", block + ".protocol", "sixel");
    if      (pr == "halfblock") o.protocol = GraphicsProtocol::HalfBlock;
    else if (pr == "kitty")     o.protocol = GraphicsProtocol::Kitty;
    else if (pr == "iterm2")    o.protocol = GraphicsProtocol::ITerm2;
    else if (pr == "sixel")     o.protocol = GraphicsProtocol::Sixel;
    else {
        std::cerr << "Warning: unknown protocol \"" << pr << "\" in [" << block
                  << "]. Falling back to sixel.\n";
        o.protocol = GraphicsProtocol::Sixel;
    }

    std::string m = config.getNestedString("art", block + ".sixel_mode",
                        defaultMode == SixelMode::Legacy ? "legacy" : "dithered");
    if (m == "legacy")        o.mode = SixelMode::Legacy;
    else if (m == "dithered") o.mode = SixelMode::Dithered;

    int pct = config.getNestedInt("art", block + ".dither_percent", 100);
    o.dither = std::clamp(pct, 0, 100) / 100.0f;
    return o;
}

//  ███╗   ███╗ █████╗ ██╗███╗   ██╗    ██████╗██████╗ ██████╗ 
//  ████╗ ████║██╔══██╗██║████╗  ██║   ██╔════╝██╔══██╗██╔══██╗
//  ██╔████╔██║███████║██║██╔██╗ ██║   ██║     ██████╔╝██████╔╝
//  ██║╚██╔╝██║██╔══██║██║██║╚██╗██║   ██║     ██╔═══╝ ██╔═══╝ 
//  ██║ ╚═╝ ██║██║  ██║██║██║ ╚████║   ╚██████╗██║     ██║     
//  ╚═╝     ╚═╝╚═╝  ╚═╝╚═╝╚═╝  ╚═══╝    ╚═════╝╚═╝     ╚═╝     
int main(){

    
   #ifdef _WIN32
          SetConsoleOutputCP(CP_UTF8); // UTF-8 output on Windows console

          // Enable VT/ANSI escape processing so 24-bit truecolor codes
          // (from the JSON "colors" section) render correctly instead of
          // printing as raw garbage on legacy conhost.exe consoles.
          HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
          DWORD consoleMode = 0;
          GetConsoleMode(hOut, &consoleMode);
          SetConsoleMode(hOut, consoleMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
   #endif




    // CONFIG MANAGEMENT----------------------------------------------------------------------------
    // ConfigMode::Dev            → src\BinaryFetch\resources\Dev_jsonc\Dev_BinaryFetch_Config.jsonc
    //                              (freely experiment, never embedded into the EXE)

    // ConfigMode::ReleaseSource  → src\BinaryFetch\resources\Default_JSON_theme_windows_RC\
    //                              Default_BinaryFetch_Config.jsonc — edit the actual shipping
    //                              default directly. Needs a rebuild to reach a real production EXE.

    // ConfigMode::Production     → C:\Users\Public\BinaryFetch\BinaryFetch_Config.jsonc
    //                              (self-heals from embedded EXE resource 101 if missing.
    //                              NEVER overwrites an existing user config.)

    ConfigMode CONFIG_MODE = ConfigMode::Production; // ← switch as needed, set to Production before shipping
    ConfigManager config(CONFIG_MODE);




    string r = config.getResetColor();

	// Anyway....this is how we're allowed to print emojis in C++ console
    // cout << u8"😄 ❤️ 🎉 🚀 ⭐ 🐱 🍕 🎮 😭 🌈\n"; 


    // ART LOADING, priority order: Video > GIF > Image > ASCII.
    // If more than one of Gif/Image/Ascii_Art is enabled in JSON, only
    // the highest-priority one that successfully loads is used — the
    // others are never even attempted, matching the existing
    // Image-then-ASCII fallback chain already in place below.
    AsciiArt art;
    TerminalImage image;
    TerminalGif gif;
    TerminalVideo video;
    ArtMode mode = ArtMode::NONE;

    bool videoEnabled = config.getNestedBool("art", "Video.enabled", false);
    bool gifEnabled   = config.getNestedBool("art", "Gif.enabled", false);



    // Priority: Video > Gif > Image > ASCII
    if (videoEnabled) {
        video.setPadding(
            config.getNestedInt("art", "Video.padding_up", 0),
            config.getNestedInt("art", "Video.padding_left", 0),
            config.getNestedInt("art", "Video.padding_right", 0));

        video.setCellWidthPx(config.getNestedInt("art", "Video.cell_width_px", 0));
        video.setCellHeightPx(config.getNestedInt("art", "Video.cell_height_px", 0));
        video.setFps(config.getNestedInt("art", "Video.fps", 60));
        video.setFlipVertical(config.getNestedBool("art", "Video.flip_vertical", false));

        video.setEncodeOptions(readEncodeOptions(config, "Video", SixelMode::Dithered));
        bool ok = video.load(
            config.getNestedString("art", "Video.video_path", ""),
            config.getNestedInt("art", "Video.image_size_percentage", 100));

        if (ok) {
            mode = ArtMode::VIDEO;
        } else {
#ifndef _WIN32
            if (!ffmpegAvailable())
                cout << "FFmpeg not found. Install FFmpeg or download the BinaryFetch FFmpeg release.\n";
            else
#endif
                cout << "Warning: video could not be loaded. Falling back.\n";
        }
    }
    bool imageEnabled = config.getNestedBool("art", "Image.enabled", false);
    bool asciiEnabled = config.getNestedBool("art", "Ascii_Art.enabled", true);

    if (mode == ArtMode::NONE && gifEnabled) {
        gif.setPadding(
            config.getNestedInt("art", "Gif.padding_up", 0),
            config.getNestedInt("art", "Gif.padding_left", 0),
            config.getNestedInt("art", "Gif.padding_right", 0));

        gif.setCellWidthPx(config.getNestedInt("art", "Gif.cell_width_px", 0));
        gif.setCellHeightPx(config.getNestedInt("art", "Gif.cell_height_px", 0));

        gif.setEncodeOptions(readEncodeOptions(config, "Gif", SixelMode::Legacy));
        bool ok = gif.load(
            config.getNestedString("art", "Gif.gif_path", ""),
            config.getNestedInt("art", "Gif.image_size_percentage", 100));

        if (ok) {
            mode = ArtMode::GIF;
        } else {
            cout << "Warning: GIF could not be loaded. Falling back.\n";
        }
    }

    if (mode == ArtMode::NONE && imageEnabled) {
        image.setPadding(
            config.getNestedInt("art", "Image.padding_up", 0),
            config.getNestedInt("art", "Image.padding_left", 0),
            config.getNestedInt("art", "Image.padding_right", 0));

        image.setCellWidthPx(config.getNestedInt("art", "Image.cell_width_px", 0));
        image.setCellHeightPx(config.getNestedInt("art", "Image.cell_height_px", 0));

        image.setEncodeOptions(readEncodeOptions(config, "Image", SixelMode::Dithered));
        bool ok = image.load(
            config.getNestedString("art", "Image.image_path", ""),
            config.getNestedInt("art", "Image.image_size_percentage", 100));

        if (ok) {
            mode = ArtMode::IMAGE;
            //image.render();
        } else {
            cout << "Warning: image could not be loaded. Falling back to ASCII.\n";
        }
    }

    if (mode == ArtMode::NONE && asciiEnabled) {
        art.setPadding(
            config.getNestedInt("art", "Ascii_Art.padding_up", 0),
            config.getNestedInt("art", "Ascii_Art.padding_left", 0),
            config.getNestedInt("art", "Ascii_Art.padding_right", 0));

        art.setColorMap(config.getAsciiColorMap());

        if (art.loadFromFile()) {
            mode = ArtMode::ASCII;
        } else {
            cout << "Warning: ASCII art could not be loaded. Continuing without art.\n";
        }
    }

    // Viewer mode: only for animated GIFs, opt-in via art.Gif.viewer_mode
    bool videoMode = (mode == ArtMode::VIDEO) && video.isLoaded();
    bool viewerMode = videoMode ||
                      ((mode == ArtMode::GIF) && gif.isLoaded() &&
                       gif.getFrameCount() > 1 &&
                       config.getNestedBool("art", "Gif.viewer_mode", false));

    // In viewer mode the printer lays out no art (the viewer places the GIF
    // itself) and all info output is captured instead of printed.
    LivePrinter lp(art, image, gif, viewerMode ? ArtMode::NONE : mode);

    std::ostringstream viewerCapture;
    std::streambuf* savedCoutBuf = nullptr;
    if (viewerMode) savedCoutBuf = cout.rdbuf(viewerCapture.rdbuf());


    // create objects of all classes here 
    OSInfo os;                           
    CPUInfo cpu;
    MemoryInfo ram;
    GPUInfo obj_gpu;
    DetailedGPUInfo detailed_gpu_info;
    StorageInfo storage;
    NetworkInfo net;
    UserInfo user;
    PerformanceInfo perf;
    DisplayInfo di;
    ExtraInfo extra;
    SystemInfo sys;

    CompactAudio c_audio;
    CompactOS c_os;
    CompactCPU c_cpu;
   // CompactScreen c_screen;
    CompactMemory c_memory;
    CompactSystem c_system;
    CompactGPU c_gpu;
    CompactPerformance c_perf;
    CompactUser c_user;
    CompactNetwork c_net;
    DiskInfo disk;
    TimeInfo time;

   


  std::map<std::string, std::function<void()>> sections;

// ==================== HEADER BANNER ====================
sections["header_settings"] = [&]() {
    if (!config.isEnabled("header_settings")) return;
    ostringstream ss;
    const string sec = "header_settings";

    ss << config.getColor(sec, "prefix_color", "")
       << config.getPrefix(sec, "prefix", "") << r;

    ss << config.getColor(sec, "label.prefix_color", "")
       << config.getPrefix(sec, "label.prefix", "") << r
       << config.getColor(sec, "label.color", "")
       << config.getLabel(sec, "label.text", "") << r
       << config.getColor(sec, "label.suffix_color", "")
       << config.getPrefix(sec, "label.suffix", "") << r;

    ss << config.getColor(sec, "suffix_color", "")
       << config.getPrefix(sec, "suffix", "") << r;

    lp.push(ss.str());
};



//   ██████╗ ██████╗ ███╗   ███╗██████╗  █████╗  ██████╗████████╗
//  ██╔════╝██╔═══██╗████╗ ████║██╔══██╗██╔══██╗██╔════╝╚══██╔══╝
//  ██║     ██║   ██║██╔████╔██║██████╔╝███████║██║        ██║   
//  ██║     ██║   ██║██║╚██╔╝██║██╔═══╝ ██╔══██║██║        ██║   
//  ╚██████╗╚██████╔╝██║ ╚═╝ ██║██║     ██║  ██║╚██████╗   ██║   
//   ╚═════╝ ╚═════╝ ╚═╝     ╚═╝╚═╝     ╚═╝  ╚═╝ ╚═════╝   ╚═╝   
//                       C O M P A C T   M O D U L E S

// ==================== COMPACT TIME ====================
sections["compact_date_and_time"] = [&]() {
    if (!config.isEnabled("compact_date_and_time")) return;
    TimeInfo time;
    ostringstream ss;
    const string sec = "compact_date_and_time";

    int spacing = config.getNestedInt(sec, "top_line_spacing", 0);
    for (int n = 0; n < spacing; n++) { lp.push(""); }

    ss << config.getColor(sec, "prefix_color", "")
       << config.getPrefix(sec, "prefix", "") << r;

    // ---- Generic label+value printer, reused by every sub-value ----
    // Joining text (colons, dashes, brackets) is NOT a separate concept —
    // it lives inside value.prefix / value.suffix of the field itself.
    auto printLV = [&](const string& path, const string& value) {
        ss << config.getColor(sec, path + ".label.prefix_color", "")
           << config.getPrefix(sec, path + ".label.prefix", "") << r
           << config.getColor(sec, path + ".label.color", "")
           << config.getLabel(sec, path + ".label.text", "") << r
           << config.getColor(sec, path + ".label.suffix_color", "")
           << config.getPrefix(sec, path + ".label.suffix", "") << r

           << config.getColor(sec, path + ".value.prefix_color", "")
           << config.getPrefix(sec, path + ".value.prefix", "") << r
           << config.getColor(sec, path + ".value.color", "")
           << value << r
           << config.getColor(sec, path + ".value.suffix_color", "")
           << config.getPrefix(sec, path + ".value.suffix", "") << r;
    };

    // Prints only the group's own label (e.g. "Time: ")
    auto printGroupLabel = [&](const string& group) {
        ss << config.getColor(sec, group + ".label.prefix_color", "")
           << config.getPrefix(sec, group + ".label.prefix", "") << r
           << config.getColor(sec, group + ".label.color", "")
           << config.getLabel(sec, group + ".label.text", "") << r
           << config.getColor(sec, group + ".label.suffix_color", "")
           << config.getPrefix(sec, group + ".label.suffix", "") << r;
    };

    std::map<std::string, std::function<void()>> fields;

    // ---------- TIME ----------
    fields["time"] = [&]() {
        if (!config.getNestedBool(sec, "time.enabled", true)) return;
        printGroupLabel("time");

        ostringstream v;

        if (config.getNestedBool(sec, "time.hour.enabled", true)) {
            v.str(""); v << setw(2) << setfill('0') << time.getHour();
            printLV("time.hour", v.str());
        }
        if (config.getNestedBool(sec, "time.minute.enabled", true)) {
            v.str(""); v << setw(2) << setfill('0') << time.getMinute();
            printLV("time.minute", v.str());
        }
        if (config.getNestedBool(sec, "time.second.enabled", true)) {
            v.str(""); v << setw(2) << setfill('0') << time.getSecond();
            printLV("time.second", v.str());
        }
    };

    // ---------- DATE ----------
    fields["date"] = [&]() {
        if (!config.getNestedBool(sec, "date.enabled", true)) return;
        printGroupLabel("date");

        ostringstream v;

        if (config.getNestedBool(sec, "date.day.enabled", true)) {
            v.str(""); v << setw(2) << setfill('0') << time.getDay();
            printLV("date.day", v.str());
        }
        if (config.getNestedBool(sec, "date.month_name.enabled", true)) {
            printLV("date.month_name", time.getMonthName());
        }
        if (config.getNestedBool(sec, "date.month_num.enabled", false)) {
            v.str(""); v << setw(2) << setfill('0') << time.getMonthNumber();
            printLV("date.month_num", v.str());
        }
        if (config.getNestedBool(sec, "date.year.enabled", true)) {
            printLV("date.year", std::to_string(time.getYearNumber()));
        }
    };

    // ---------- WEEK ----------
    fields["week"] = [&]() {
        if (!config.getNestedBool(sec, "week.enabled", true)) return;
        printGroupLabel("week");

        if (config.getNestedBool(sec, "week.num.enabled", true)) {
            printLV("week.num", std::to_string(time.getWeekNumber()));
        }
        if (config.getNestedBool(sec, "week.day_name.enabled", true)) {
            printLV("week.day_name", time.getDayName());
        }
    };

    // ---------- LEAP YEAR ----------
    fields["leap_year"] = [&]() {
        if (!config.getNestedBool(sec, "leap_year.enabled", true)) return;
        printGroupLabel("leap_year");

        if (config.getNestedBool(sec, "leap_year.val.enabled", true)) {
            printLV("leap_year.val", time.getLeapYear());
        }
    };

    static const std::vector<std::string> defaultOrder =
        {"time", "date", "week", "leap_year"};
    auto order = config.getStringArray(sec, "order", defaultOrder);

    runOrderedFields(order, fields, ss);

    lp.push(ss.str());
};

// ==================== COMPACT OPERATING SYSTEM ====================
sections["compact_operating_system"] = [&]() {
    if (!config.isEnabled("compact_operating_system")) return;
    ostringstream ss;
    const string sec = "compact_operating_system";

    int spacing = config.getNestedInt(sec, "top_line_spacing", 0);
    for (int n = 0; n < spacing; n++) { lp.push(""); }

    ss << config.getColor(sec, "prefix_color", "")
       << config.getPrefix(sec, "prefix", "") << r;

    ss << config.getColor(sec, "label.prefix_color", "")
       << config.getPrefix(sec, "label.prefix", "") << r
       << config.getColor(sec, "label.color", "")
       << config.getLabel(sec, "label.text", "OS") << r
       << config.getColor(sec, "label.suffix_color", "")
       << config.getPrefix(sec, "label.suffix", ": ") << r;

    // Same 5-key label/value printer as every other section.
    auto printLV = [&](const string& path, const string& value) {
        ss << config.getColor(sec, path + ".label.prefix_color", "")
           << config.getPrefix(sec, path + ".label.prefix", "") << r
           << config.getColor(sec, path + ".label.color", "")
           << config.getLabel(sec, path + ".label.text", "") << r
           << config.getColor(sec, path + ".label.suffix_color", "")
           << config.getPrefix(sec, path + ".label.suffix", "") << r

           << config.getColor(sec, path + ".value.prefix_color", "")
           << config.getPrefix(sec, path + ".value.prefix", "") << r
           << config.getColor(sec, path + ".value.color", "")
           << value << r
           << config.getColor(sec, path + ".value.suffix_color", "")
           << config.getPrefix(sec, path + ".value.suffix", "") << r;
    };

    std::map<std::string, std::function<void()>> fields;

    fields["name"] = [&]() {
        if (!config.getNestedBool(sec, "name.enabled", true)) return;
        printLV("name", c_os.getOSName());
    };

    fields["build"] = [&]() {
        if (!config.getNestedBool(sec, "build.enabled", true)) return;
        printLV("build", c_os.getOSBuild());
    };

    fields["arch"] = [&]() {
        if (!config.getNestedBool(sec, "arch.enabled", true)) return;
        printLV("arch", c_os.getArchitecture());
    };

    fields["uptime"] = [&]() {
        if (!config.getNestedBool(sec, "uptime.enabled", true)) return;
        printLV("uptime", c_os.getUptime());
    };

    static const std::vector<std::string> defaultOrder =
        {"name", " ", "build", " ", "arch", " ", "uptime"};
    auto order = config.getStringArray(sec, "order", defaultOrder);

    runOrderedFields(order, fields, ss);

    lp.push(ss.str());
};

// -------------compact processor------------
sections["compact_processor"] = [&]() {
    if (!config.isEnabled("compact_processor")) return;
    ostringstream ss;
    const string sec = "compact_processor";

    int spacing = config.getNestedInt(sec, "top_line_spacing", 0);
    for (int n = 0; n < spacing; n++) { lp.push(""); }

    // Section prefix — bare prefix is allowed ONLY here, at depth 0.
    ss << config.getColor(sec, "prefix_color", "")
       << config.getPrefix(sec, "prefix", "") << r;

    // Section label ("CPU: ") — same label shape as everywhere else.
    ss << config.getColor(sec, "label.prefix_color", "")
       << config.getPrefix(sec, "label.prefix", "") << r
       << config.getColor(sec, "label.color", "")
       << config.getLabel(sec, "label.text", "CPU") << r
       << config.getColor(sec, "label.suffix_color", "")
       << config.getPrefix(sec, "label.suffix", ": ") << r;

    // Generic label+value printer — identical shape to compact_date_and_time.
    // Brackets, dividers, @-symbols and units are not special concepts:
    // they live in whichever neighbouring field touches them.
    auto printLV = [&](const string& path, const string& value) {
        ss << config.getColor(sec, path + ".label.prefix_color", "")
           << config.getPrefix(sec, path + ".label.prefix", "") << r
           << config.getColor(sec, path + ".label.color", "")
           << config.getLabel(sec, path + ".label.text", "") << r
           << config.getColor(sec, path + ".label.suffix_color", "")
           << config.getPrefix(sec, path + ".label.suffix", "") << r

           << config.getColor(sec, path + ".value.prefix_color", "")
           << config.getPrefix(sec, path + ".value.prefix", "") << r
           << config.getColor(sec, path + ".value.color", "")
           << value << r
           << config.getColor(sec, path + ".value.suffix_color", "")
           << config.getPrefix(sec, path + ".value.suffix", "") << r;
    };

    std::map<std::string, std::function<void()>> fields;

fields["cores"] = [&]() {
    if (!config.getNestedBool(sec, "cores.enabled", true)) return;
    ostringstream v;
    v << c_cpu.getCPUCores();
    printLV("cores", v.str());
};

fields["threads"] = [&]() {
    if (!config.getNestedBool(sec, "threads.enabled", true)) return;
    ostringstream v;
    v << c_cpu.getCPUThreads();
    printLV("threads", v.str());
};

    fields["name"] = [&]() {
        if (!config.getNestedBool(sec, "name.enabled", true)) return;
        printLV("name", c_cpu.getCPUName());
    };

    fields["clock"] = [&]() {
        if (!config.getNestedBool(sec, "clock.enabled", true)) return;
        ostringstream v;
        v << fixed << setprecision(2) << c_cpu.getClockSpeed();
        printLV("clock", v.str());
    };

    static const std::vector<std::string> defaultOrder =
        {"cores", "threads", " ", "name", " ", "clock"};
    auto order = config.getStringArray(sec, "order", defaultOrder);

    runOrderedFields(order, fields, ss);

    lp.push(ss.str());
};

// ==================== COMPACT GPU ====================
sections["compact_graphics_card"] = [&]() {
    if (!config.isEnabled("compact_graphics_card")) return;
    ostringstream ss;
    const string sec = "compact_graphics_card";

    int spacing = config.getNestedInt(sec, "top_line_spacing", 0);
    for (int n = 0; n < spacing; n++) { lp.push(""); }

    ss << config.getColor(sec, "prefix_color", "")
       << config.getPrefix(sec, "prefix", "") << r;

    ss << config.getColor(sec, "label.prefix_color", "")
       << config.getPrefix(sec, "label.prefix", "") << r
       << config.getColor(sec, "label.color", "")
       << config.getLabel(sec, "label.text", "GPU") << r
       << config.getColor(sec, "label.suffix_color", "")
       << config.getPrefix(sec, "label.suffix", ": ") << r;

    auto printLV = [&](const string& path, const string& value) {
        ss << config.getColor(sec, path + ".label.prefix_color", "")
           << config.getPrefix(sec, path + ".label.prefix", "") << r
           << config.getColor(sec, path + ".label.color", "")
           << config.getLabel(sec, path + ".label.text", "") << r
           << config.getColor(sec, path + ".label.suffix_color", "")
           << config.getPrefix(sec, path + ".label.suffix", "") << r

           << config.getColor(sec, path + ".value.prefix_color", "")
           << config.getPrefix(sec, path + ".value.prefix", "") << r
           << config.getColor(sec, path + ".value.color", "")
           << value << r
           << config.getColor(sec, path + ".value.suffix_color", "")
           << config.getPrefix(sec, path + ".value.suffix", "") << r;
    };

    std::map<std::string, std::function<void()>> fields;

    fields["name"] = [&]() {
        if (!config.getNestedBool(sec, "name.enabled", true)) return;
        printLV("name", c_gpu.getGPUName());
    };

    fields["usage"] = [&]() {
        if (!config.getNestedBool(sec, "usage.enabled", true)) return;
        ostringstream v;
        v << c_gpu.getGPUUsagePercent();
        printLV("usage", v.str());
    };

    fields["vram"] = [&]() {
        if (!config.getNestedBool(sec, "vram.enabled", true)) return;
        ostringstream v;
        v << c_gpu.getVRAMGB();
        printLV("vram", v.str());
    };

    fields["freq"] = [&]() {
        if (!config.getNestedBool(sec, "freq.enabled", true)) return;
        ostringstream v;
        v << c_gpu.getGPUFrequency();
        printLV("freq", v.str());
    };

    static const std::vector<std::string> defaultOrder =
        {"name", " ", "usage", " ", "vram", " ", "freq"};
    auto order = config.getStringArray(sec, "order", defaultOrder);

    runOrderedFields(order, fields, ss);

    lp.push(ss.str());
};

// ==================== COMPACT DISPLAY ====================
sections["compact_display_monitor"] = [&]() {
    if (!config.isEnabled("compact_display_monitor")) return;
    CompactScreen screenDetector;
    auto screens = screenDetector.getScreens();
    const string sec = "compact_display_monitor";

    int spacing = config.getNestedInt(sec, "top_line_spacing", 0);
    for (int n = 0; n < spacing; n++) { lp.push(""); }

    if (screens.empty()) {
        ostringstream ss;
        ss << config.getColor(sec, "prefix_color", "")
           << config.getPrefix(sec, "prefix", "") << r
           << config.getColor(sec, "label.color", "")
           << config.getLabel(sec, "label.text", "Display") << r
           << config.getColor(sec, "label.suffix_color", "")
           << config.getPrefix(sec, "label.suffix", ": ") << r
           << config.getColor(sec, "no_displays.color", "")
           << config.getLabel(sec, "no_displays.text", "No displays detected") << r;
        lp.push(ss.str());
        return;
    }

    // Same 5-key label/value printer as everywhere else.
    auto printLV = [&](ostringstream& ss, const string& path, const string& value) {
        ss << config.getColor(sec, path + ".label.prefix_color", "")
           << config.getPrefix(sec, path + ".label.prefix", "") << r
           << config.getColor(sec, path + ".label.color", "")
           << config.getLabel(sec, path + ".label.text", "") << r
           << config.getColor(sec, path + ".label.suffix_color", "")
           << config.getPrefix(sec, path + ".label.suffix", "") << r

           << config.getColor(sec, path + ".value.prefix_color", "")
           << config.getPrefix(sec, path + ".value.prefix", "") << r
           << config.getColor(sec, path + ".value.color", "")
           << value << r
           << config.getColor(sec, path + ".value.suffix_color", "")
           << config.getPrefix(sec, path + ".value.suffix", "") << r;
    };

    for (size_t i = 0; i < screens.size(); ++i) {
        const auto& screen = screens[i];
        ostringstream ss;

        ss << config.getColor(sec, "prefix_color", "")
           << config.getPrefix(sec, "prefix", "") << r;

        // "Display N: " — the " N" is a runtime index and stays in C++.
        ss << config.getColor(sec, "label.color", "")
           << config.getLabel(sec, "label.text", "Display ") << (i + 1) << r
           << config.getColor(sec, "label.suffix_color", "")
           << config.getPrefix(sec, "label.suffix", "") << r;

        std::map<std::string, std::function<void()>> fields;

        fields["name"] = [&]() {
            if (!config.getNestedBool(sec, "name.enabled", true)) return;
            printLV(ss, "name", screen.name);
        };

        fields["resolution_w"] = [&]() {
            if (!config.getNestedBool(sec, "resolution_w.enabled", true)) return;
            ostringstream v; v << screen.native_width;
            printLV(ss, "resolution_w", v.str());
        };

        fields["resolution_h"] = [&]() {
            if (!config.getNestedBool(sec, "resolution_h.enabled", true)) return;
            ostringstream v; v << screen.native_height;
            printLV(ss, "resolution_h", v.str());
        };

        fields["scale"] = [&]() {
            if (!config.getNestedBool(sec, "scale.enabled", true)) return;
            ostringstream v; v << screen.scale_percent;
            printLV(ss, "scale", v.str());
        };

        fields["upscale"] = [&]() {
            if (!config.getNestedBool(sec, "upscale.enabled", false)) return;
            ostringstream v; v << screen.upscale;
            printLV(ss, "upscale", v.str());
        };

        fields["refresh"] = [&]() {
            if (!config.getNestedBool(sec, "refresh.enabled", true)) return;
            ostringstream v; v << screen.refresh_rate;
            printLV(ss, "refresh", v.str());
        };

        static const std::vector<std::string> defaultOrder =
            {"name", "", "resolution_w", "resolution_h", "", "scale", "", "upscale", "", "refresh"};
        auto order = config.getStringArray(sec, "order", defaultOrder);

        runOrderedFields(order, fields, ss);

        lp.push(ss.str());
    }
};

// ==================== COMPACT MEMORY ====================
sections["compact_system_memory"] = [&]() {
    if (!config.isEnabled("compact_system_memory")) return;
    ostringstream ss;
    const string sec = "compact_system_memory";

    int spacing = config.getNestedInt(sec, "top_line_spacing", 0);
    for (int n = 0; n < spacing; n++) { lp.push(""); }

    ss << config.getColor(sec, "prefix_color", "")
       << config.getPrefix(sec, "prefix", "") << r;

    ss << config.getColor(sec, "label.prefix_color", "")
       << config.getPrefix(sec, "label.prefix", "") << r
       << config.getColor(sec, "label.color", "")
       << config.getLabel(sec, "label.text", "Memory") << r
       << config.getColor(sec, "label.suffix_color", "")
       << config.getPrefix(sec, "label.suffix", ": ") << r;

    auto printLV = [&](const string& path, const string& value) {
        ss << config.getColor(sec, path + ".label.prefix_color", "")
           << config.getPrefix(sec, path + ".label.prefix", "") << r
           << config.getColor(sec, path + ".label.color", "")
           << config.getLabel(sec, path + ".label.text", "") << r
           << config.getColor(sec, path + ".label.suffix_color", "")
           << config.getPrefix(sec, path + ".label.suffix", "") << r

           << config.getColor(sec, path + ".value.prefix_color", "")
           << config.getPrefix(sec, path + ".value.prefix", "") << r
           << config.getColor(sec, path + ".value.color", "")
           << value << r
           << config.getColor(sec, path + ".value.suffix_color", "")
           << config.getPrefix(sec, path + ".value.suffix", "") << r;
    };

    std::map<std::string, std::function<void()>> fields;

    fields["total"] = [&]() {
        if (!config.getNestedBool(sec, "total.enabled", true)) return;
        ostringstream v; v << c_memory.get_total_memory();
        printLV("total", v.str());
    };

    fields["free"] = [&]() {
        if (!config.getNestedBool(sec, "free.enabled", true)) return;
        ostringstream v; v << c_memory.get_free_memory();
        printLV("free", v.str());
    };

    fields["percent"] = [&]() {
        if (!config.getNestedBool(sec, "percent.enabled", true)) return;
        ostringstream v; v << c_memory.get_used_memory_percent();
        printLV("percent", v.str());
    };

    static const std::vector<std::string> defaultOrder =
        {"total", " ", "free", " ", "percent"};
    auto order = config.getStringArray(sec, "order", defaultOrder);

    runOrderedFields(order, fields, ss);

    lp.push(ss.str());
};

sections["compact_audio_devices"] = [&]() {
    if (!config.isEnabled("compact_audio_devices")) return;
    const string sec = "compact_audio_devices";

    auto printLabelOnly = [&](ostringstream& ss, const string& path) {
        ss << config.getColor(sec, path + ".label.prefix_color", "")
           << config.getPrefix(sec, path + ".label.prefix", "") << r
           << config.getColor(sec, path + ".label.color", "")
           << config.getLabel(sec, path + ".label.text", "") << r
           << config.getColor(sec, path + ".label.suffix_color", "")
           << config.getPrefix(sec, path + ".label.suffix", "") << r;
    };

    auto printValueOnly = [&](ostringstream& ss, const string& path, const string& value) {
        ss << config.getColor(sec, path + ".value.prefix_color", "")
           << config.getPrefix(sec, path + ".value.prefix", "") << r
           << config.getColor(sec, path + ".value.color", "")
           << value << r
           << config.getColor(sec, path + ".value.suffix_color", "")
           << config.getPrefix(sec, path + ".value.suffix", "") << r;
    };

    std::map<std::string, std::function<void()>> fields;

    fields["input"] = [&]() {
        if (!config.getNestedBool(sec, "input.enabled", true)) return;
        ostringstream ss;

        int spacing = config.getNestedInt(sec, "input.top_line_spacing", 0);
        for (int n = 0; n < spacing; n++) { lp.push(""); }

        printLabelOnly(ss, "input");
        printValueOnly(ss, "input.device", c_audio.active_audio_input());
        printValueOnly(ss, "input.status", c_audio.active_audio_input_status());

        lp.push(ss.str());
    };

    fields["output"] = [&]() {
        if (!config.getNestedBool(sec, "output.enabled", true)) return;
        ostringstream ss;

        int spacing = config.getNestedInt(sec, "output.top_line_spacing", 0);
        for (int n = 0; n < spacing; n++) { lp.push(""); }

        printLabelOnly(ss, "output");
        printValueOnly(ss, "output.device", c_audio.active_audio_output());
        printValueOnly(ss, "output.status", c_audio.active_audio_output_status());

        lp.push(ss.str());
    };

    static const std::vector<std::string> defaultOrder = {"input", "output"};
    auto order = config.getStringArray(sec, "order", defaultOrder);

    for (const auto& key : order) {
        auto it = fields.find(key);
        if (it != fields.end()) it->second();
    }
};   

// ==================== COMPACT PERFORMANCE ====================
sections["compact_resource_usage"] = [&]() {
    if (!config.isEnabled("compact_resource_usage")) return;
    ostringstream ss;
    const string sec = "compact_resource_usage";

    int spacing = config.getNestedInt(sec, "top_line_spacing", 0);
    for (int n = 0; n < spacing; n++) { lp.push(""); }

    ss << config.getColor(sec, "prefix_color", "")
       << config.getPrefix(sec, "prefix", "") << r;

    ss << config.getColor(sec, "label.prefix_color", "")
       << config.getPrefix(sec, "label.prefix", "") << r
       << config.getColor(sec, "label.color", "")
       << config.getLabel(sec, "label.text", "Performance") << r
       << config.getColor(sec, "label.suffix_color", "")
       << config.getPrefix(sec, "label.suffix", ": ") << r;

    // Each stat is one "(Label: value%)" block — same 5-key shape.
    auto printLV = [&](const string& path, const string& value) {
        ss << config.getColor(sec, path + ".label.prefix_color", "")
           << config.getPrefix(sec, path + ".label.prefix", "") << r
           << config.getColor(sec, path + ".label.color", "")
           << config.getLabel(sec, path + ".label.text", "") << r
           << config.getColor(sec, path + ".label.suffix_color", "")
           << config.getPrefix(sec, path + ".label.suffix", "") << r

           << config.getColor(sec, path + ".value.prefix_color", "")
           << config.getPrefix(sec, path + ".value.prefix", "") << r
           << config.getColor(sec, path + ".value.color", "")
           << value << r
           << config.getColor(sec, path + ".value.suffix_color", "")
           << config.getPrefix(sec, path + ".value.suffix", "") << r;
    };

    std::map<std::string, std::function<void()>> fields;

    fields["cpu"] = [&]() {
        if (!config.getNestedBool(sec, "cpu.enabled", true)) return;
        ostringstream v; v << c_perf.getCPUUsage();
        printLV("cpu", v.str());
    };

    fields["gpu"] = [&]() {
        if (!config.getNestedBool(sec, "gpu.enabled", true)) return;
        ostringstream v; v << c_perf.getGPUUsage();
        printLV("gpu", v.str());
    };

    fields["ram"] = [&]() {
        if (!config.getNestedBool(sec, "ram.enabled", true)) return;
        ostringstream v; v << c_perf.getRAMUsage();
        printLV("ram", v.str());
    };

    fields["disk"] = [&]() {
        if (!config.getNestedBool(sec, "disk.enabled", true)) return;
        ostringstream v; v << c_perf.getDiskUsage();
        printLV("disk", v.str());
    };

    static const std::vector<std::string> defaultOrder =
        {"cpu", " ", "gpu", " ", "ram", " ", "disk"};
    auto order = config.getStringArray(sec, "order", defaultOrder);

    runOrderedFields(order, fields, ss);

    lp.push(ss.str());
};

// ==================== COMPACT USER ====================
sections["compact_user_account"] = [&]() {
    if (!config.isEnabled("compact_user_account")) return;
    ostringstream ss;
    const string sec = "compact_user_account";

    int spacing = config.getNestedInt(sec, "top_line_spacing", 0);
    for (int n = 0; n < spacing; n++) { lp.push(""); }

    ss << config.getColor(sec, "prefix_color", "")
       << config.getPrefix(sec, "prefix", "") << r;

    ss << config.getColor(sec, "label.prefix_color", "")
       << config.getPrefix(sec, "label.prefix", "") << r
       << config.getColor(sec, "label.color", "")
       << config.getLabel(sec, "label.text", "User") << r
       << config.getColor(sec, "label.suffix_color", "")
       << config.getPrefix(sec, "label.suffix", ": ") << r;

    auto printLV = [&](const string& path, const string& value) {
        ss << config.getColor(sec, path + ".label.prefix_color", "")
           << config.getPrefix(sec, path + ".label.prefix", "") << r
           << config.getColor(sec, path + ".label.color", "")
           << config.getLabel(sec, path + ".label.text", "") << r
           << config.getColor(sec, path + ".label.suffix_color", "")
           << config.getPrefix(sec, path + ".label.suffix", "") << r

           << config.getColor(sec, path + ".value.prefix_color", "")
           << config.getPrefix(sec, path + ".value.prefix", "") << r
           << config.getColor(sec, path + ".value.color", "")
           << value << r
           << config.getColor(sec, path + ".value.suffix_color", "")
           << config.getPrefix(sec, path + ".value.suffix", "") << r;
    };

    std::map<std::string, std::function<void()>> fields;

    fields["username"] = [&]() {
        if (!config.getNestedBool(sec, "username.enabled", true)) return;
        printLV("username", c_user.getUsername());
    };

    fields["domain"] = [&]() {
        if (!config.getNestedBool(sec, "domain.enabled", true)) return;
        printLV("domain", c_user.getDomain());
    };

    fields["type"] = [&]() {
        if (!config.getNestedBool(sec, "type.enabled", true)) return;
        printLV("type", c_user.isAdmin());
    };

    static const std::vector<std::string> defaultOrder =
        {"username", " ", "domain", " ", "type"};
    auto order = config.getStringArray(sec, "order", defaultOrder);

    runOrderedFields(order, fields, ss);

    lp.push(ss.str());
};


// ==================== COMPACT NETWORK ====================
sections["compact_network_connection"] = [&]() {
    if (!config.isEnabled("compact_network_connection")) return;
    ostringstream ss;
    const string sec = "compact_network_connection";

    int spacing = config.getNestedInt(sec, "top_line_spacing", 0);
    for (int n = 0; n < spacing; n++) { lp.push(""); }

    ss << config.getColor(sec, "prefix_color", "")
       << config.getPrefix(sec, "prefix", "") << r;

    ss << config.getColor(sec, "label.prefix_color", "")
       << config.getPrefix(sec, "label.prefix", "") << r
       << config.getColor(sec, "label.color", "")
       << config.getLabel(sec, "label.text", "Network") << r
       << config.getColor(sec, "label.suffix_color", "")
       << config.getPrefix(sec, "label.suffix", ": ") << r;

    auto printLV = [&](const string& path, const string& value) {
        ss << config.getColor(sec, path + ".label.prefix_color", "")
           << config.getPrefix(sec, path + ".label.prefix", "") << r
           << config.getColor(sec, path + ".label.color", "")
           << config.getLabel(sec, path + ".label.text", "") << r
           << config.getColor(sec, path + ".label.suffix_color", "")
           << config.getPrefix(sec, path + ".label.suffix", "") << r

           << config.getColor(sec, path + ".value.prefix_color", "")
           << config.getPrefix(sec, path + ".value.prefix", "") << r
           << config.getColor(sec, path + ".value.color", "")
           << value << r
           << config.getColor(sec, path + ".value.suffix_color", "")
           << config.getPrefix(sec, path + ".value.suffix", "") << r;
    };

    std::map<std::string, std::function<void()>> fields;

    fields["name"] = [&]() {
        if (!config.getNestedBool(sec, "name.enabled", true)) return;
        printLV("name", c_net.get_network_name());
    };

    fields["type"] = [&]() {
        if (!config.getNestedBool(sec, "type.enabled", true)) return;
        printLV("type", c_net.get_network_type());
    };

    fields["ip"] = [&]() {
        if (!config.getNestedBool(sec, "ip.enabled", true)) return;
        printLV("ip", c_net.get_network_ip());
    };

    static const std::vector<std::string> defaultOrder =
        {"name", " ", "type", " ", "ip"};
    auto order = config.getStringArray(sec, "order", defaultOrder);

    runOrderedFields(order, fields, ss);

    lp.push(ss.str());
};

// ==================== COMPACT DISK ====================
sections["compact_disk_storage"] = [&]() {
    if (!config.isEnabled("compact_disk_storage")) return;
    const string sec = "compact_disk_storage";

    auto printLV = [&](ostringstream& out, const string& path, const string& value) {
        out << config.getColor(sec, path + ".value.prefix_color", "")
            << config.getPrefix(sec, path + ".value.prefix", "") << r
            << config.getColor(sec, path + ".value.color", "")
            << value << r
            << config.getColor(sec, path + ".value.suffix_color", "")
            << config.getPrefix(sec, path + ".value.suffix", "") << r;
    };

    auto printHeader = [&](ostringstream& out, const string& group,
                           const string& defaultText) {
        int spacing = config.getNestedInt(sec, group + ".top_line_spacing", 0);
        for (int n = 0; n < spacing; n++) { lp.push(""); }

        out << config.getColor(sec, group + ".prefix_color", "")
            << config.getPrefix(sec, group + ".prefix", "") << r
            << config.getColor(sec, group + ".label.prefix_color", "")
            << config.getPrefix(sec, group + ".label.prefix", "") << r
            << config.getColor(sec, group + ".label.color", "")
            << config.getLabel(sec, group + ".label.text", defaultText) << r
            << config.getColor(sec, group + ".label.suffix_color", "")
            << config.getPrefix(sec, group + ".label.suffix", ": ") << r;
    };

    // ---------- DISK USAGE ----------
    if (config.getNestedBool(sec, "usage.enabled", true)) {
        auto disks = disk.getAllDiskUsage();
        ostringstream ss;
        printHeader(ss, "usage", "Disk Usage");

        for (const auto& d : disks) {
            printLV(ss, "usage.letter", string(1, d.first[0]));
            ostringstream v;
            v << fixed << setprecision(1) << d.second;
            printLV(ss, "usage.size", v.str());
        }
        lp.push(ss.str());
    }

    // ---------- DISK CAPACITY ----------
    if (config.getNestedBool(sec, "capacity.enabled", true)) {
        auto caps = disk.getDiskCapacity();
        ostringstream sc;
        printHeader(sc, "capacity", "Disk Cap");

        for (const auto& c : caps) {
            printLV(sc, "capacity.letter", string(1, c.first[0]));
            ostringstream v;
            v << c.second;
            printLV(sc, "capacity.size", v.str());
        }
        lp.push(sc.str());
    }
};

//  ██████╗ ███████╗████████╗ █████╗ ██╗██╗     ███████╗██████╗     ███╗   ███╗███████╗███╗   ███╗ ██████╗ ██████╗ ██╗   ██╗
//  ██╔══██╗██╔════╝╚══██╔══╝██╔══██╗██║██║     ██╔════╝██╔══██╗    ████╗ ████║██╔════╝████╗ ████║██╔═══██╗██╔══██╗╚██╗ ██╔╝
//  ██║  ██║█████╗     ██║   ███████║██║██║     █████╗  ██████╔╝    ██╔████╔██║█████╗  ██╔████╔██║██║   ██║██████╔╝ ╚████╔╝ 
//  ██║  ██║██╔══╝     ██║   ██╔══██║██║██║     ██╔══╝  ██╔══██╗    ██║╚██╔╝██║██╔══╝  ██║╚██╔╝██║██║   ██║██╔══██╗  ╚██╔╝  
//  ██████╔╝███████╗   ██║   ██║  ██║██║███████╗███████╗██████╔╝    ██║ ╚═╝ ██║███████╗██║ ╚═╝ ██║╚██████╔╝██║  ██║   ██║   
//  ╚═════╝ ╚══════╝   ╚═╝   ╚═╝  ╚═╝╚═╝╚══════╝╚══════╝╚═════╝     ╚═╝     ╚═╝╚══════╝╚═╝     ╚═╝ ╚═════╝ ╚═╝  ╚═╝   ╚═╝   
//  This section displays comprehensive system memory information:
//  1. SUMMARY  - Total, free, and used percentage of system RAM
//  2. MODULES  - Per-stick capacity, type, and speed for each installed
//     memory module
//
//  Output Example:
//  #- Memory Info -------------------------#
//   (Total: 32 GB) (Free: 18 GB) (Used: 44%)
//   Memory 0 : (Used: 44%) 16GB DDR5 6000MHz
//   Memory 1 : (Used: 44%) 16GB DDR5 6000MHz

sections["detailed_system_memory"] = [&]() {
    if (!config.isEnabled("detailed_system_memory")) return;

    // line spacing json driven
    int spacing = config.getNestedInt("detailed_system_memory","top_line_spacing",0);
    for (int n = 0; n < spacing; n++) {lp.push("");}

    // ---------- HEADER ----------
    if (config.getNestedBool("detailed_system_memory", "sections.header", true)) {
        ostringstream ss;
        ss << config.getColor("detailed_system_memory", "header.prefix_color", "")
           << config.getPrefix("detailed_system_memory", "header.prefix", "") << r
           << config.getColor("detailed_system_memory", "header.text_color", "")
           << config.getLabel("detailed_system_memory", "header.text", "") << r
           << config.getColor("detailed_system_memory", "header.suffix_color", "")
           << config.getPrefix("detailed_system_memory", "header.suffix", "") << r;
        lp.push(ss.str());
    }

    // ---------- SUMMARY (TOTAL, FREE + bar, USED% + bar) ----------
    if (config.getNestedBool("detailed_system_memory", "sections.total", true) ||
        config.getNestedBool("detailed_system_memory", "sections.free", true) ||
        config.getNestedBool("detailed_system_memory", "sections.used_percentage", true)) {

        ostringstream ss;

        float usedPercent = ram.getUsedPercentage();
        float freePercent = 100.0f - usedPercent;

        // Generic helper: prints one bracketed "(Label [bar] value unit)" block, fully JSON-driven per field
        auto addMemField = [&](const string& field, auto val, bool hasVisual, float percent) {
            if (!config.getNestedBool("detailed_system_memory", "sections." + field, true)) return;

            ss << config.getColor("detailed_system_memory", "fields." + field + ".prefix_color", "")
               << config.getPrefix("detailed_system_memory", "fields." + field + ".prefix", "") << r

               << config.getColor("detailed_system_memory", "fields." + field + ".bracket_color", "")
               << config.getPrefix("detailed_system_memory", "fields." + field + ".bracket_open", "(") << r

               << config.getColor("detailed_system_memory", "fields." + field + ".label_color", "")
               << config.getLabel("detailed_system_memory", "fields." + field + ".label", "") << r;

            if (hasVisual) {
                std::string bar = makeVisualizer(percent, config, "detailed_system_memory", field);
                if (!bar.empty()) ss << bar << " ";
            }

            ss << config.getColor("detailed_system_memory", "fields." + field + ".value_color", "")
               << val << r

               << config.getColor("detailed_system_memory", "fields." + field + ".unit_color", "")
               << config.getLabel("detailed_system_memory", "fields." + field + ".unit", "") << r

               << config.getColor("detailed_system_memory", "fields." + field + ".bracket_color", "")
               << config.getPrefix("detailed_system_memory", "fields." + field + ".bracket_close", ")") << r;
        };

        // ---- Register each orderable field as a named lambda ----
        std::map<std::string, std::function<void()>> fields;

        fields["total"] = [&]() {
            addMemField("total", ram.getTotal(), false, 0.0f);
        };

        fields["free"] = [&]() {
            addMemField("free", ram.getFree(), true, freePercent);
        };

        fields["used_percentage"] = [&]() {
            addMemField("used_percentage", static_cast<int>(usedPercent), true, usedPercent);
        };

        // ---- Run fields in the order JSON specifies, with spacing controlled by trailing spaces in each entry ----
        static const std::vector<std::string> defaultOrder =
            {"total ", "free ", "used_percentage"};
        auto order = config.getStringArray("detailed_system_memory", "order", defaultOrder);

        runOrderedFields(order, fields, ss);

        lp.push(ss.str());
    }

    // ---------- MODULES (each module line is separately orderable) ----------
    if (config.getNestedBool("detailed_system_memory", "sections.modules", true)) {
        const auto& modules = ram.getModules();

        for (size_t i = 0; i < modules.size(); ++i) {
            string cap = modules[i].capacity;
            int num = 0;
            try { num = stoi(cap); }
            catch (...) { num = 0; }
            ostringstream capNum;
            capNum << setw(2) << setfill('0') << num;

            ostringstream ss;

            // ---- Register each orderable module sub-field as a named lambda ----
            std::map<std::string, std::function<void()>> moduleFields;

            moduleFields["label"] = [&]() {
                ss << config.getColor("detailed_system_memory", "modules.fields.label.prefix_color", "")
                   << config.getPrefix("detailed_system_memory", "modules.fields.label.prefix", "") << r
                   << config.getColor("detailed_system_memory", "modules.fields.label.text_color", "")
                   << config.getLabel("detailed_system_memory", "modules.fields.label.text", "Memory ") << i << r
                   << config.getColor("detailed_system_memory", "modules.fields.label.separator_color", "")
                   << config.getPrefix("detailed_system_memory", "modules.fields.label.separator", " : ") << r;
            };

            moduleFields["used"] = [&]() {
                ss << config.getColor("detailed_system_memory", "modules.fields.used.bracket_color", "")
                   << config.getPrefix("detailed_system_memory", "modules.fields.used.bracket_open", "(") << r
                   << config.getColor("detailed_system_memory", "modules.fields.used.label_color", "")
                   << config.getLabel("detailed_system_memory", "modules.fields.used.label", "Used: ") << r
                   << config.getColor("detailed_system_memory", "modules.fields.used.value_color", "")
                   << ram.getUsedPercentage()
                   << config.getColor("detailed_system_memory", "modules.fields.used.unit_color", "")
                   << config.getLabel("detailed_system_memory", "modules.fields.used.unit", "%") << r
                   << config.getColor("detailed_system_memory", "modules.fields.used.bracket_color", "")
                   << config.getPrefix("detailed_system_memory", "modules.fields.used.bracket_close", ")") << r;
            };

            moduleFields["capacity"] = [&]() {
                ss << config.getColor("detailed_system_memory", "modules.fields.capacity.value_color", "")
                   << capNum.str() << r
                   << config.getColor("detailed_system_memory", "modules.fields.capacity.unit_color", "")
                   << config.getLabel("detailed_system_memory", "modules.fields.capacity.unit", "GB") << r;
            };

            moduleFields["type"] = [&]() {
                ss << config.getColor("detailed_system_memory", "modules.fields.type.value_color", "")
                   << modules[i].type << r;
            };

            moduleFields["speed"] = [&]() {
                ss << config.getColor("detailed_system_memory", "modules.fields.speed.value_color", "")
                   << modules[i].speed << r;
            };

            // ---- Run module sub-fields in the order JSON specifies (independent order, separate from the summary line) ----
            static const std::vector<std::string> defaultModuleOrder =
                {"label", "used ", "capacity ", "type ", "speed"};
            auto moduleOrder = config.getStringArray("detailed_system_memory", "modules.order", defaultModuleOrder);

            runOrderedFields(moduleOrder, moduleFields, ss);

            lp.push(ss.str());
        }
    }
};


//  ██████╗ ███████╗████████╗ █████╗ ██╗██╗     ███████╗██████╗     ██████╗ ██╗███████╗██╗  ██╗
//  ██╔══██╗██╔════╝╚══██╔══╝██╔══██╗██║██║     ██╔════╝██╔══██╗    ██╔══██╗██║██╔════╝██║ ██╔╝
//  ██║  ██║█████╗     ██║   ███████║██║██║     █████╗  ██████╔╝    ██║  ██║██║███████╗█████╔╝ 
//  ██║  ██║██╔══╝     ██║   ██╔══██║██║██║     ██╔══╝  ██╔══██╗    ██║  ██║██║╚════██║██╔═██╗ 
//  ██████╔╝███████╗   ██║   ██║  ██║██║███████╗███████╗██████╔╝    ██████╔╝██║███████║██║  ██╗
//  ╚═════╝ ╚══════╝   ╚═╝   ╚═╝  ╚═╝╚═╝╚══════╝╚══════╝╚═════╝     ╚═════╝ ╚═╝╚══════╝╚═╝  ╚═╝
//                         D E T A I L E D   S T O R A G E
//  This section displays comprehensive disk information in two main parts:
//  1. STORAGE SUMMARY - Shows each disk with capacity, usage, file system,
//     and external/internal status
//  2. DISK PERFORMANCE - Displays read/write speeds and serial numbers
//  3. PREDICTED PERFORMANCE - Estimated speeds (if enabled)
//
//  Output Example:
//  ------------------------- STORAGE SUMMARY --------------------------
//   SSD Disk (C:) [ (Used)  218.90 GiB / 237.10 GiB    92% - NTFS  Int ]
//   HDD Disk (D:) [ (Used)  189.10 GiB / 465.76 GiB    40% - NTFS  Int ]
//   USB Disk (G:) [ (Used)  104.02 GiB / 112.64 GiB    92% - NTFS  Ext ]
//
//   -------------------- DISK PERFORMANCE & DETAILS --------------------
//  Disk (C:) [ Read: 1225.44 MB/s | Write:  131.03 MB/s | SN-1000 Int ]
//  Disk (D:) [ Read:  128.76 MB/s | Write:  111.68 MB/s | SN-1001 Int ]
//  Disk (G:) [ Read:  151.20 MB/s | Write:    3.73 MB/s | SN-1002 Ext ]

// ----------------- DETAILED STORAGE SECTION -----------------

sections["detailed_disk_storage"] = [&]() {
    if (!config.isEnabled("detailed_disk_storage")) return;

    auto fmt_storage = [](const string& v) -> string {
        ostringstream o; double n = 0.0;
        try { n = stod(v); } catch (...) { n = 0.0; }
        o << fixed << setprecision(2) << setw(7) << right << setfill(' ') << n;
        return o.str();
    };

    auto fmt_speed = [](const string& v) -> string {
        ostringstream o; double n = 0.0;
        try { n = stod(v); } catch (...) { n = 0.0; }
        o << fixed << setprecision(2) << n;
        string s = o.str();
        int pad = 7 - static_cast<int>(s.size());
        if (pad < 0) pad = 0;
        return string(pad, ' ') + s;
    };

    auto fmt_percentage = [](int p) -> string {
        ostringstream o; o << right << setw(4) << p << "%";
        return o.str();
    };

    // zero-padded percentage for the used/free visualizer bars (e.g. 08 instead of 8)
    auto fmt_pct2 = [](float p) -> string {
        ostringstream o; o << setw(2) << setfill('0') << static_cast<int>(p);
        return o.str();
    };

    vector<storage_data> all_disks_captured;

    //  STORAGE SUMMARY 
    if (config.getNestedBool("detailed_disk_storage", "sections.storage_summary", true)) {
        int spacing = config.getNestedInt("detailed_disk_storage", "storage_summary.top_line_spacing", 0);
        for (int n = 0; n < spacing; n++) lp.push("");

        if (config.getNestedBool("detailed_disk_storage", "storage_summary.header.show", true)) {
            ostringstream ss;
            ss << config.getNestedColor("detailed_disk_storage", "storage_summary.header.prefix_color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.header.prefix", "") << r
               << config.getNestedColor("detailed_disk_storage", "storage_summary.header.text_color", "") << config.getLabel("detailed_disk_storage", "storage_summary.header.text", "") << r
               << config.getNestedColor("detailed_disk_storage", "storage_summary.header.suffix_color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.header.suffix", "") << r;
            lp.push(ss.str());
        }

        storage.process_storage_info([&](const storage_data& d) {
            all_disks_captured.push_back(d);
            ostringstream ss;
            std::map<std::string, std::function<void()>> fields;

            fields["storage_type"] = [&]() {
                if (!config.getNestedBool("detailed_disk_storage", "storage_summary.fields.storage_type.show", true)) return;
                ss << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.storage_type.value_color", "") << d.storage_type << r;
            };

            fields["drive_letter"] = [&]() {
                if (!config.getNestedBool("detailed_disk_storage", "storage_summary.fields.drive_letter.show", true)) return;
                ss << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.drive_letter.label_color", "") << config.getLabel("detailed_disk_storage", "storage_summary.fields.drive_letter.label", "Disk") << r
                   << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.drive_letter.letter_prefix_color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.fields.drive_letter.letter_prefix", "(") << r
                   << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.drive_letter.letter_color", "") << d.drive_letter << r
                   << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.drive_letter.letter_suffix_color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.fields.drive_letter.letter_suffix", ")") << r;
            };

            fields["usage_block"] = [&]() {
                ss << config.getNestedColor("detailed_disk_storage", "storage_summary.brackets.square_color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.brackets.square_open", "[") << r;

                if (config.getNestedBool("detailed_disk_storage", "storage_summary.fields.used_label.show", true)) {
                    ss << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.used_label.prefix_color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.fields.used_label.prefix", " ") << r
                       << config.getNestedColor("detailed_disk_storage", "storage_summary.brackets.round_color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.brackets.round_open", "(") << r
                       << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.used_label.value_color", "") << config.getLabel("detailed_disk_storage", "storage_summary.fields.used_label.text", "") << r
                       << config.getNestedColor("detailed_disk_storage", "storage_summary.brackets.round_color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.brackets.round_close", ")") << r
                       << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.used_label.suffix_color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.fields.used_label.suffix", " ") << r;
                }

                if (config.getNestedBool("detailed_disk_storage", "storage_summary.fields.used_space.show", true)) {
                    ss << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.used_space.value_color", "") << fmt_storage(d.used_space) << r
                       << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.used_space.unit_color", "") << config.getLabel("detailed_disk_storage", "storage_summary.fields.used_space.unit", "") << r;
                }

                if (config.getNestedBool("detailed_disk_storage", "storage_summary.separator.show", true)) {
                    ss << config.getNestedColor("detailed_disk_storage", "storage_summary.separator.color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.separator.text", "") << r;
                }

                if (config.getNestedBool("detailed_disk_storage", "storage_summary.fields.total_space.show", true)) {
                    ss << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.total_space.value_color", "") << fmt_storage(d.total_space) << r
                       << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.total_space.unit_color", "") << config.getLabel("detailed_disk_storage", "storage_summary.fields.total_space.unit", "") << r;
                }

                if (config.getNestedBool("detailed_disk_storage", "storage_summary.fields.used_percentage.show", true)) {
                    ss << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.used_percentage.spacer_color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.fields.used_percentage.spacer", " ") << r
                       << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.used_percentage.prefix_color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.fields.used_percentage.prefix", "") << r
                       << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.used_percentage.value_color", "") << fmt_percentage(d.used_percentage) << r
                       << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.used_percentage.suffix_color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.fields.used_percentage.suffix", "") << r;
                }

                ss << config.getNestedColor("detailed_disk_storage", "storage_summary.dash.color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.dash.text", "") << r
                   << config.getNestedColor("detailed_disk_storage", "storage_summary.dash.suffix_color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.dash.suffix", " ") << r;

                if (config.getNestedBool("detailed_disk_storage", "storage_summary.fields.file_system.show", true)) {
                    ss << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.file_system.value_color", "") << d.file_system << r
                       << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.file_system.suffix_color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.fields.file_system.suffix", " ") << r;
                }

                if (config.getNestedBool("detailed_disk_storage", "storage_summary.fields.external_status.show", true)) {
                    if (d.is_external)
                        ss << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.external_status.external_color", "") << config.getLabel("detailed_disk_storage", "storage_summary.fields.external_status.external_text", "") << r;
                    else
                        ss << config.getNestedColor("detailed_disk_storage", "storage_summary.fields.external_status.internal_color", "") << config.getLabel("detailed_disk_storage", "storage_summary.fields.external_status.internal_text", "") << r;
                }

                ss << config.getNestedColor("detailed_disk_storage", "storage_summary.brackets.square_close_prefix_color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.brackets.square_close_prefix", " ") << r
                   << config.getNestedColor("detailed_disk_storage", "storage_summary.brackets.square_color", "") << config.getPrefix("detailed_disk_storage", "storage_summary.brackets.square_close", "]") << r;
            };

            auto addUsageVisualizer = [&](const string& field, float percent) {
                if (!config.getNestedBool("detailed_disk_storage", "fields." + field + ".show", true)) return;

                ss << config.getNestedColor("detailed_disk_storage", "fields." + field + ".prefix_color", "") << config.getPrefix("detailed_disk_storage", "fields." + field + ".prefix", "") << r
                   << config.getNestedColor("detailed_disk_storage", "fields." + field + ".label_color", "") << config.getLabel("detailed_disk_storage", "fields." + field + ".label", "") << r;

                std::string bar = makeVisualizer(percent, config, "detailed_disk_storage", field);
                if (!bar.empty()) {
                    ss << bar << config.getNestedColor("detailed_disk_storage", "fields." + field + ".bar_gap_color", "") << config.getPrefix("detailed_disk_storage", "fields." + field + ".bar_gap", " ") << r;
                }

                ss << config.getNestedColor("detailed_disk_storage", "fields." + field + ".value_color", "") << fmt_pct2(percent) << r
                   << config.getNestedColor("detailed_disk_storage", "fields." + field + ".unit_color", "") << config.getLabel("detailed_disk_storage", "fields." + field + ".unit", "%") << r
                   << config.getNestedColor("detailed_disk_storage", "fields." + field + ".suffix_color", "") << config.getPrefix("detailed_disk_storage", "fields." + field + ".suffix", "") << r;
            };

            fields["used_visualizer"] = [&]() { addUsageVisualizer("used_visualizer", static_cast<float>(d.used_percentage)); };
            fields["free_visualizer"] = [&]() { addUsageVisualizer("free_visualizer", 100.0f - static_cast<float>(d.used_percentage)); };

            static const std::vector<std::string> defaultOrder = {"storage_type ", "drive_letter ", "usage_block ", "used_visualizer ", "free_visualizer"};
            auto order = config.getStringArray("detailed_disk_storage", "storage_summary.order", defaultOrder);
            runOrderedFields(order, fields, ss);

            lp.push(ss.str());
        });
    }

    //  DISK PERFORMANCE 
    if (!all_disks_captured.empty() && config.getNestedBool("detailed_disk_storage", "sections.disk_performance", true)) {
        int spacing = config.getNestedInt("detailed_disk_storage", "disk_performance.top_line_spacing", 0);
        for (int n = 0; n < spacing; n++) lp.push("");

        if (config.getNestedBool("detailed_disk_storage", "disk_performance.header.show", true)) {
            ostringstream ss;
            ss << config.getNestedColor("detailed_disk_storage", "disk_performance.header.prefix_color", "") << config.getPrefix("detailed_disk_storage", "disk_performance.header.prefix", "") << r
               << config.getNestedColor("detailed_disk_storage", "disk_performance.header.text_color", "") << config.getLabel("detailed_disk_storage", "disk_performance.header.text", "") << r
               << config.getNestedColor("detailed_disk_storage", "disk_performance.header.suffix_color", "") << config.getPrefix("detailed_disk_storage", "disk_performance.header.suffix", "") << r;
            lp.push(ss.str());
        }

        for (const auto& d : all_disks_captured) {
            ostringstream ss;

            if (config.getNestedBool("detailed_disk_storage", "disk_performance.fields.drive_letter.show", true)) {
                ss << config.getNestedColor("detailed_disk_storage", "disk_performance.fields.drive_letter.label_color", "") << config.getLabel("detailed_disk_storage", "disk_performance.fields.drive_letter.label", "Disk") << r
                   << config.getNestedColor("detailed_disk_storage", "disk_performance.fields.drive_letter.letter_prefix_color", "") << config.getPrefix("detailed_disk_storage", "disk_performance.fields.drive_letter.letter_prefix", "(") << r
                   << config.getNestedColor("detailed_disk_storage", "disk_performance.fields.drive_letter.letter_color", "") << d.drive_letter << r
                   << config.getNestedColor("detailed_disk_storage", "disk_performance.fields.drive_letter.letter_suffix_color", "") << config.getPrefix("detailed_disk_storage", "disk_performance.fields.drive_letter.letter_suffix", ")") << r
                   << " ";
            }

            ss << config.getNestedColor("detailed_disk_storage", "disk_performance.brackets.square_color", "") << config.getPrefix("detailed_disk_storage", "disk_performance.brackets.square_open", "[") << r << " ";

            if (config.getNestedBool("detailed_disk_storage", "disk_performance.fields.read_speed.show", true)) {
                ss << config.getNestedColor("detailed_disk_storage", "disk_performance.fields.read_speed.label_color", "") << config.getLabel("detailed_disk_storage", "disk_performance.fields.read_speed.label", "") << r
                   << config.getNestedColor("detailed_disk_storage", "disk_performance.fields.read_speed.value_color", "") << fmt_speed(d.read_speed) << r
                   << " " << config.getNestedColor("detailed_disk_storage", "disk_performance.fields.read_speed.unit_color", "") << config.getLabel("detailed_disk_storage", "disk_performance.fields.read_speed.unit", "") << r;
            }

            bool wantsWrite = config.getNestedBool("detailed_disk_storage", "disk_performance.fields.write_speed.show", true);
            bool wantsSerial = config.getNestedBool("detailed_disk_storage", "disk_performance.fields.serial_number.show", true);
            bool wantsStatus = config.getNestedBool("detailed_disk_storage", "disk_performance.fields.external_status.show", true);
            bool pipeEnabled = config.getNestedBool("detailed_disk_storage", "disk_performance.pipe.show", true);

            if (pipeEnabled && (wantsWrite || wantsSerial || wantsStatus)) {
                ss << " " << config.getNestedColor("detailed_disk_storage", "disk_performance.pipe.color", "") << config.getPrefix("detailed_disk_storage", "disk_performance.pipe.text", "|") << r << " ";
            }

            if (wantsWrite) {
                ss << config.getNestedColor("detailed_disk_storage", "disk_performance.fields.write_speed.label_color", "") << config.getLabel("detailed_disk_storage", "disk_performance.fields.write_speed.label", "") << r
                   << config.getNestedColor("detailed_disk_storage", "disk_performance.fields.write_speed.value_color", "") << fmt_speed(d.write_speed) << r
                   << " " << config.getNestedColor("detailed_disk_storage", "disk_performance.fields.write_speed.unit_color", "") << config.getLabel("detailed_disk_storage", "disk_performance.fields.write_speed.unit", "") << r;
            }

            if (pipeEnabled && (wantsSerial || wantsStatus)) {
                ss << " " << config.getNestedColor("detailed_disk_storage", "disk_performance.pipe.color", "") << config.getPrefix("detailed_disk_storage", "disk_performance.pipe.text", "|") << r << " ";
            }

            if (wantsSerial) {
                ss << config.getNestedColor("detailed_disk_storage", "disk_performance.fields.serial_number.value_color", "") << config.getPrefix("detailed_disk_storage", "disk_performance.fields.serial_number.prefix", "") << d.serial_number << r;
            }

            if (wantsStatus) {
                ss << " ";
                if (d.is_external)
                    ss << config.getNestedColor("detailed_disk_storage", "disk_performance.fields.external_status.external_color", "") << config.getLabel("detailed_disk_storage", "disk_performance.fields.external_status.external_text", "") << r;
                else
                    ss << config.getNestedColor("detailed_disk_storage", "disk_performance.fields.external_status.internal_color", "") << config.getLabel("detailed_disk_storage", "disk_performance.fields.external_status.internal_text", "") << r;
            }

            ss << " " << config.getNestedColor("detailed_disk_storage", "disk_performance.brackets.square_color", "") << config.getPrefix("detailed_disk_storage", "disk_performance.brackets.square_close", "]") << r;

            lp.push(ss.str());
        }
    }

    if (all_disks_captured.empty()) {
        lp.push(config.getLabel("detailed_disk_storage", "no_drives", ""));
    }
};



//  ███╗   ██╗███████╗████████╗██╗    ██╗ ██████╗ ██████╗ ██╗  ██╗
//  ████╗  ██║██╔════╝╚══██╔══╝██║    ██║██╔═══██╗██╔══██╗██║ ██╔╝
//  ██╔██╗ ██║█████╗     ██║   ██║ █╗ ██║██║   ██║██████╔╝█████╔╝ 
//  ██║╚██╗██║██╔══╝     ██║   ██║███╗██║██║   ██║██╔══██╗██╔═██╗ 
//  ██║ ╚████║███████╗   ██║   ╚███╔███╔╝╚██████╔╝██║  ██║██║  ██╗
//  ╚═╝  ╚═══╝╚══════╝   ╚═╝    ╚══╝╚══╝  ╚═════╝ ╚═╝  ╚═╝╚═╝  ╚═╝
//                      D E T A I L E D   N E T W O R K
//  This section displays comprehensive network information including:
//  1. Network Name      - The name of the active network connection
//  2. Network Type      - Type of network (Ethernet, Wi-Fi, etc.)
//  3. Local IP Address  - The local IPv4 address of the machine
//  4. Public IP Address - The external/public IP address
//  5. Locale            - The geographic location based on public IP
//  6. MAC Address       - The physical hardware address of the adapter
//  7. Upload Speed      - The average upload speed of the connection
//  8. Download Speed    - The average download speed of the connection
//
//  Output Example:
//  #- Network Info ---------------------------------------------------#
//  ~ Network Name            : Ethernet
//  ~ Network Type            : Ethernet
//  ~ Local IP                : 192.168.1.100
//  ~ Public IP:              : 203.0.113.42
//  ~ Locale                  : US, California
//  ~ Mac address             : 00:1A:2B:3C:4D:5E
//  ~ avg upload speed        : 10.5 Mbps
//  ~ avg download speed      : 85.2 Mbps
sections["detailed_network_connection"] = [&]() {
    if (!config.isEnabled("detailed_network_connection")) return;
    // line spacing json driven
    int spacing = config.getNestedInt("detailed_network_connection","top_line_spacing",0);
    for (int n = 0; n < spacing; n++) {lp.push("");}

    const string sec = "detailed_network_connection";

    // Network header
    if (config.getNestedBool(sec, "header.show", true)) {
        ostringstream ss;
        ss << config.getColor(sec, "header.prefix_color", "") << config.getPrefix(sec, "header.prefix", "") << r
           << config.getColor(sec, "header.text_color", "")   << config.getLabel(sec, "header.text", "")     << r
           << config.getColor(sec, "header.suffix_color", "") << config.getPrefix(sec, "header.suffix", "")  << r;
        lp.push(ss.str());
    }

    // Generic field printer: fields.<key>.{<pfx_key>_prefix, label, label_suffix, value_suffix} + colors
    auto field = [&](const string& key, const string& pfxKey, const string& value) {
        if (!config.getNestedBool(sec, "fields." + key + ".show", true)) return;

        ostringstream ss;
        ss << config.getColor(sec, "fields." + key + "." + pfxKey + "_prefix_color", "")
           << config.getPrefix(sec, "fields." + key + "." + pfxKey + "_prefix", "") << r

           << config.getColor(sec, "fields." + key + ".label_color", "")
           << config.getLabel(sec, "fields." + key + ".label", "") << r

           << config.getColor(sec, "fields." + key + ".label_suffix_color", "")
           << config.getPrefix(sec, "fields." + key + ".label_suffix", "") << r

           << config.getColor(sec, "fields." + key + ".value_color", "")
           << value << r

           << config.getColor(sec, "fields." + key + ".value_suffix_color", "")
           << config.getPrefix(sec, "fields." + key + ".value_suffix", "") << r;

        lp.push(ss.str());
    };

    // ---- Register each orderable field as a named lambda ----
    std::map<std::string, std::function<void()>> fields;

    fields["name"]      = [&]() { field("name",      "name",      net.get_network_name()); };
    fields["type"]      = [&]() { field("type",      "type",      c_net.get_network_type()); };
    fields["local_ip"]  = [&]() { field("local_ip",  "local_ip",  net.get_local_ip()); };
    fields["public_ip"] = [&]() { field("public_ip", "public_ip", net.get_public_ip()); };
    fields["locale"]    = [&]() { field("locale",    "locale",    net.get_locale()); };
    fields["mac"]       = [&]() { field("mac",       "mac",       net.get_mac_address()); };
    fields["upload"]    = [&]() { field("upload",    "upload",    net.get_network_upload_speed()); };
    fields["download"]  = [&]() { field("download",  "download",  net.get_network_download_speed()); };

    // ---- Run fields in the order JSON specifies ----
    // Each field prints its own line (unlike the compact sections), so no
    // trailing-space spacing trick is needed here — just sequence control.
    static const std::vector<std::string> defaultOrder =
        {"name", "type", "local_ip", "public_ip", "locale", "mac", "upload", "download"};
    auto order = config.getStringArray(sec, "order", defaultOrder);

    for (const auto& key : order) {
        auto it = fields.find(key);
        if (it != fields.end()) it->second();
    }
};

//  ██████╗ ██╗   ██╗███╗   ███╗███╗   ███╗██╗   ██╗
//  ██╔══██╗██║   ██║████╗ ████║████╗ ████║╚██╗ ██╔╝
//  ██║  ██║██║   ██║██╔████╔██║██╔████╔██║ ╚████╔╝ 
//  ██║  ██║██║   ██║██║╚██╔╝██║██║╚██╔╝██║  ╚██╔╝  
//  ██████╔╝╚██████╔╝██║ ╚═╝ ██║██║ ╚═╝ ██║   ██║   
//  ╚═════╝  ╚═════╝ ╚═╝     ╚═╝╚═╝     ╚═╝   ╚═╝   
//                   D E T A I L E D   D U M M Y   N E T W O R K
//  This section displays dummy/example network information for testing:
//  1. Network Name      - Example: "InterCentury"
//  2. Network Type      - Example: "Ethernet"
//  3. Local IP Address  - Example: "192.168.1.42"
//  4. Read Speed         - Example: "812.45 Mbps"
//  5. Write Speed        - Example: "634.10 Mbps"
//  All values, labels, colors, prefixes, and units are fully JSON-driven.
//
//  Output Example:
//  #- Network Info ---------------------------------------------------#
//  ~ Network Name            : InterCentury
//  ~ Network Type            : Ethernet
//  ~ Local IP                : 192.168.1.42
//  ~ Read Speed              : 812.45 Mbps
//  ~ Write Speed             : 634.10 Mbps

sections["dummy_network_info"] = [&]() {
    if (!config.isEnabled("dummy_network_info")) return;
    
    // line spacing json driven
    int spacing = config.getNestedInt("dummy_network_info","top_line_spacing",0);
    for (int n = 0; n < spacing; n++) {lp.push("");}

    const string sec = "dummy_network_info";

    // ---------- HEADER ----------
    if (config.getNestedBool(sec, "header.show", true)) {
        ostringstream ss;
        ss << config.getNestedColor(sec, "header.prefix_color", "") << config.getPrefix(sec, "header.prefix", "") << r
           << config.getNestedColor(sec, "header.text_color", "")   << config.getLabel(sec, "header.text", "")     << r
           << config.getNestedColor(sec, "header.suffix_color", "") << config.getPrefix(sec, "header.suffix", "")  << r;
        lp.push(ss.str());
    }

    // Generic field printer: fields.<key>.{prefix, label, label_suffix, value, value_suffix} + colors
    auto field = [&](const string& key) {
        if (!config.getNestedBool(sec, "fields." + key + ".show", true)) return;

        ostringstream ss;
        ss << config.getNestedColor(sec, "fields." + key + ".prefix_color", "")
           << config.getPrefix(sec, "fields." + key + ".prefix", "") << r

           << config.getNestedColor(sec, "fields." + key + ".label_color", "")
           << config.getLabel(sec, "fields." + key + ".label", "") << r

           << config.getNestedColor(sec, "fields." + key + ".label_suffix_color", "")
           << config.getPrefix(sec, "fields." + key + ".label_suffix", "") << r

           << config.getNestedColor(sec, "fields." + key + ".value_color", "")
           << config.getLabel(sec, "fields." + key + ".value", "") << r

           << config.getNestedColor(sec, "fields." + key + ".value_suffix_color", "")
           << config.getLabel(sec, "fields." + key + ".value_suffix", "") << r;

        lp.push(ss.str());
    };

    // ---- Register each orderable field as a named lambda ----
    std::map<std::string, std::function<void()>> fields;

    fields["name"]        = [&]() { field("name"); };
    fields["type"]        = [&]() { field("type"); };
    fields["local_ip"]    = [&]() { field("local_ip"); };
    fields["read_speed"]  = [&]() { field("read_speed"); };
    fields["write_speed"] = [&]() { field("write_speed"); };

    // ---- Run fields in the order JSON specifies ----
    // Each field prints its own line, so this only controls sequence,
    // not inter-field spacing (unlike the compact single-line sections).
    static const std::vector<std::string> defaultOrder =
        {"name", "type", "local_ip", "read_speed", "write_speed"};
    auto order = config.getStringArray(sec, "order", defaultOrder);

    for (const auto& key : order) {
        auto it = fields.find(key);
        if (it != fields.end()) it->second();
    }
};

//   ██████╗ ███████╗    ██╗███╗   ██╗███████╗ ██████╗ 
//  ██╔═══██╗██╔════╝    ██║████╗  ██║██╔════╝██╔═══██╗
//  ██║   ██║███████╗    ██║██╔██╗ ██║█████╗  ██║   ██║
//  ██║   ██║╚════██║    ██║██║╚██╗██║██╔══╝  ██║   ██║
//  ╚██████╔╝███████║    ██║██║ ╚████║██║     ╚██████╔╝
//   ╚═════╝ ╚══════╝    ╚═╝╚═╝  ╚═══╝╚═╝      ╚═════╝ 
//                    D E T A I L E D   O P E R A T I N G   S Y S T E M
//  This section displays comprehensive OS information including:
//  1. Name          - OS name (e.g., "Windows 11 Pro")
//  2. Build         - OS build/version number
//  3. Architecture  - System architecture (e.g., "64-bit")
//  4. Kernel        - Kernel version info
//  5. Uptime        - System uptime since last boot
//  6. Install Date  - OS installation date
//  7. Serial        - OS serial number
//  All labels, values, colors, prefixes, and toggles are fully JSON-driven
//  via the "detailed_operating_system" config block (aliased as "detailed_operating_system").
//
//  Output Example:
//  #- Operating System -----------------------------------------#
//  ~ Name                    : Windows 11 Pro
//  ~ Build                   : 22631.3737
//  ~ Architecture             : 64-bit
//  ~ Kernel                  : 10.0.22631
//  ~ Uptime                  : 3d 4h 12m
//  ~ Install Date            : 2024-01-15
//  ~ Serial                  : XXXXX-XXXXX-XXXXX-XXXXX
sections["detailed_operating_system"] = [&]() {
    if (!config.isEnabled("detailed_operating_system")) return;
        
        // line spacing json driven
        int spacing = config.getNestedInt("detailed_operating_system","top_line_spacing",0);
        for (int n = 0; n < spacing; n++) {lp.push("");}

        const string sec = "detailed_operating_system";

        // Header
        if (config.getNestedBool(sec, "header.show", true)) {
            ostringstream ss;
            ss << config.getNestedColor(sec, "header.prefix_color", "") << config.getPrefix(sec, "header.prefix", "") << r
               << config.getNestedColor(sec, "header.text_color", "")   << config.getLabel(sec, "header.text", "")     << r
               << config.getNestedColor(sec, "header.suffix_color", "") << config.getPrefix(sec, "header.suffix", "")  << r;
            lp.push(ss.str());
        }

        // Generic field printer: fields.<key>.{<pfx>_prefix, label, label_suffix, value_suffix} + colors
        auto field = [&](const string& key, const string& pfxKey, const string& value) {
            if (!config.getNestedBool(sec, "fields." + key + ".show", true)) return;

            ostringstream ss;
            ss << config.getNestedColor(sec, "fields." + key + "." + pfxKey + "_prefix_color", "")
               << config.getPrefix(sec, "fields." + key + "." + pfxKey + "_prefix", "") << r

               << config.getNestedColor(sec, "fields." + key + ".label_color", "")
               << config.getLabel(sec, "fields." + key + ".label", "") << r

               << config.getNestedColor(sec, "fields." + key + ".label_suffix_color", "")
               << config.getPrefix(sec, "fields." + key + ".label_suffix", "") << r

               << config.getNestedColor(sec, "fields." + key + ".value_color", "")
               << value << r

               << config.getNestedColor(sec, "fields." + key + ".value_suffix_color", "")
               << config.getPrefix(sec, "fields." + key + ".value_suffix", "") << r;

            lp.push(ss.str());
        };

        // ---- Register each orderable field as a named lambda ----
        std::map<std::string, std::function<void()>> fields;

        fields["name"]         = [&]() { field("name",         "name",         os.GetOSName()); };
        fields["build"]        = [&]() { field("build",        "build",        os.GetOSVersion()); };
        fields["architecture"] = [&]() { field("architecture", "architecture", os.GetOSArchitecture()); };
        fields["kernel"]       = [&]() { field("kernel",       "kernel",       os.get_os_kernel_info()); };
        fields["uptime"]       = [&]() { field("uptime",       "uptime",       os.get_os_uptime()); };
        fields["install_date"] = [&]() { field("install_date", "install_date", os.get_os_install_date()); };
        fields["serial"]       = [&]() { field("serial",       "serial",       os.get_os_serial_number()); };

        // ---- Run fields in the order JSON specifies ----
        static const std::vector<std::string> defaultOrder =
            {"name", "build", "architecture", "kernel", "uptime", "install_date", "serial"};
        auto order = config.getStringArray(sec, "order", defaultOrder);

        for (const auto& key : order) {
            auto it = fields.find(key);
            if (it != fields.end()) it->second();
        }
    };
//   ██████╗██████╗ ██╗   ██╗    ██╗███╗   ██╗███████╗ ██████╗ 
//  ██╔════╝██╔══██╗██║   ██║    ██║████╗  ██║██╔════╝██╔═══██╗
//  ██║     ██████╔╝██║   ██║    ██║██╔██╗ ██║█████╗  ██║   ██║
//  ██║     ██╔═══╝ ██║   ██║    ██║██║╚██╗██║██╔══╝  ██║   ██║
//  ╚██████╗██║     ╚██████╔╝    ██║██║ ╚████║██║     ╚██████╔╝
//   ╚═════╝╚═╝      ╚═════╝     ╚═╝╚═╝  ╚═══╝╚═╝      ╚═════╝ 
//                       D E T A I L E D   P R O C E S S O R

sections["detailed_processor"] = [&]() {
    if (!config.isEnabled("detailed_processor")) return;

    // line spacing json driven
    int spacing = config.getNestedInt("detailed_processor","top_line_spacing",0);
    for (int n = 0; n < spacing; n++) {lp.push("");}

    const string sec = "detailed_processor";

    // Header
    if (config.getNestedBool(sec, "header.show", true)) {
        ostringstream ss;
        ss << config.getNestedColor(sec, "header.prefix_color", "")
           << config.getPrefix(sec, "header.prefix", "") << r
           << config.getNestedColor(sec, "header.text_color", "")
           << config.getLabel(sec, "header.text", "") << r
           << config.getNestedColor(sec, "header.suffix_color", "")
           << config.getPrefix(sec, "header.suffix", "") << r;
        lp.push(ss.str());
    }

    // Generic field printer: fields.<key>.{<pfxKey>_prefix, label, label_suffix, value_suffix} + colors
    auto field = [&](const string& key, const string& pfxKey, const string& value, const string& defaultSuffix = "") {
        if (!config.getNestedBool(sec, "fields." + key + ".show", true)) return;

        ostringstream ss;
        ss << config.getNestedColor(sec, "fields." + key + "." + pfxKey + "_prefix_color", "")
           << config.getPrefix(sec, "fields." + key + "." + pfxKey + "_prefix", "") << r

           << config.getNestedColor(sec, "fields." + key + ".label_color", "")
           << config.getLabel(sec, "fields." + key + ".label", "") << r

           << config.getNestedColor(sec, "fields." + key + ".label_suffix_color", "")
           << config.getPrefix(sec, "fields." + key + ".label_suffix", "") << r

           << config.getNestedColor(sec, "fields." + key + ".value_color", "")
           << value << r

           << config.getNestedColor(sec, "fields." + key + ".value_suffix_color", "")
           << config.getPrefix(sec, "fields." + key + ".value_suffix", defaultSuffix) << r;

        lp.push(ss.str());
    };

    // ---- Register each orderable field as a named lambda ----
    std::map<std::string, std::function<void()>> fields;

    fields["brand"]              = [&]() { field("brand",              "brand",              cpu.get_cpu_info()); };
    fields["utilization"]        = [&]() { field("utilization",        "utilization",        std::to_string(cpu.get_cpu_utilization()), "%"); };
    fields["speed"]              = [&]() { field("speed",              "speed",              cpu.get_cpu_speed()); };
    fields["base_speed"]         = [&]() { field("base_speed",         "base_speed",         cpu.get_cpu_base_speed()); };
    fields["cores"]              = [&]() { field("cores",              "cores",              std::to_string(cpu.get_cpu_cores())); };
    fields["logical_processors"] = [&]() { field("logical_processors", "logical_processors", std::to_string(cpu.get_cpu_logical_processors())); };
    fields["sockets"]            = [&]() { field("sockets",            "sockets",            std::to_string(cpu.get_cpu_sockets())); };
    fields["virtualization"]     = [&]() { field("virtualization",     "virtualization",     cpu.get_cpu_virtualization()); };
    fields["l1_cache"]           = [&]() { field("l1_cache",           "l1_cache",           cpu.get_cpu_l1_cache()); };
    fields["l2_cache"]           = [&]() { field("l2_cache",           "l2_cache",           cpu.get_cpu_l2_cache()); };
    fields["l3_cache"]           = [&]() { field("l3_cache",           "l3_cache",           cpu.get_cpu_l3_cache()); };


    // ---- Run fields in the order JSON specifies ----
    static const std::vector<std::string> defaultOrder =
        {"brand", "utilization", "speed", "base_speed", "cores", "logical_processors", "sockets", "virtualization", "l1_cache", "l2_cache", "l3_cache"};
    auto order = config.getStringArray(sec, "order", defaultOrder);

    for (const auto& key : order) {
        auto it = fields.find(key);
        if (it != fields.end()) it->second();
    }
};

//   ██████╗██████╗ ██╗   ██╗    ██╗███╗   ██╗███████╗ ██████╗ 
//  ██╔════╝██╔══██╗██║   ██║    ██║████╗  ██║██╔════╝██╔═══██╗
//  ██║  ███╗██████╔╝██║   ██║    ██║██╔██╗ ██║█████╗  ██║   ██║
//  ██║   ██║██╔═══╝ ██║   ██║    ██║██║╚██╗██║██╔══╝  ██║   ██║
//  ╚██████╔╝██║     ╚██████╔╝    ██║██║ ╚████║██║     ╚██████╔╝
//   ╚═════╝ ╚═╝      ╚═════╝     ╚═╝╚═╝  ╚═══╝╚═╝      ╚═════╝ 
//                    D E T A I L E D   G R A P H I C S   C A R D
sections["detailed_graphics_card"] = [&]() {
    if (!config.isEnabled("detailed_graphics_card")) return;

    // line spacing json driven
    int spacing = config.getNestedInt("detailed_graphics_card","top_line_spacing",0);
    for (int n = 0; n < spacing; n++) {lp.push("");}

    auto all_gpu_info = obj_gpu.get_all_gpu_info();

    if (all_gpu_info.empty()) {

        // Header
        if (config.getNestedBool("detailed_graphics_card", "header.show", true)) {
            ostringstream ss;
            ss << config.getNestedColor("detailed_graphics_card", "header.prefix_color", "")
               << config.getPrefix("detailed_graphics_card", "header.prefix", "") << r
               << config.getNestedColor("detailed_graphics_card", "header.text_color", "")
               << config.getLabel("detailed_graphics_card", "header.text", "") << r
               << config.getNestedColor("detailed_graphics_card", "header.suffix_color", "")
               << config.getPrefix("detailed_graphics_card", "header.suffix", "") << r;
            lp.push(ss.str());
        }

        lp.push(
            config.getColor("detailed_graphics_card", "error_color", "")
            + config.getLabel("detailed_graphics_card", "error_text", "No GPU detected.")
            + r
        );
    }
    else {

        // Main Header
        if (config.getNestedBool("detailed_graphics_card", "header.show", true)) {
            ostringstream ss;
            ss << config.getNestedColor("detailed_graphics_card", "header.prefix_color", "")
               << config.getPrefix("detailed_graphics_card", "header.prefix", "") << r
               << config.getNestedColor("detailed_graphics_card", "header.text_color", "")
               << config.getLabel("detailed_graphics_card", "header.text", "") << r
               << config.getNestedColor("detailed_graphics_card", "header.suffix_color", "")
               << config.getPrefix("detailed_graphics_card", "header.suffix", "") << r;
            lp.push(ss.str());
        }

        //   ALL GPUs LOOP  (toggle via "show_gpu_list": true/false)
        //   true  -> loop every detected GPU (original behaviour)
        //   false -> skip the loop entirely
        if (config.getNestedBool("detailed_graphics_card", "show_gpu_list", true)) {

            for (size_t i = 0; i < all_gpu_info.size(); ++i) {
                auto& g = all_gpu_info[i];

                // GPU index line
                if (config.getNestedBool("detailed_graphics_card", "gpu_header.show", true)) {
                    ostringstream label;

                    if (i == 0) {
                        label << config.getNestedColor("detailed_graphics_card", "gpu_header.index_color", "")
                              << config.getLabel("detailed_graphics_card", "gpu_header.text", "GPU ")
                              << (i + 1) << r;
                    }
                    else {
                        label << config.getNestedColor("detailed_graphics_card", "gpu_header.prefix_color", "")
                              << config.getPrefix("detailed_graphics_card", "gpu_header.prefix", "") << r
                              << config.getNestedColor("detailed_graphics_card", "gpu_header.index_color", "")
                              << config.getLabel("detailed_graphics_card", "gpu_header.text", "GPU ")
                              << (i + 1) << r
                              << config.getNestedColor("detailed_graphics_card", "gpu_header.suffix_color", "")
                              << config.getPrefix("detailed_graphics_card", "gpu_header.suffix", "") << r;
                    }

                    lp.push(label.str());
                }

                // ---- Register each orderable field as a named lambda ----
                std::map<std::string, std::function<void()>> fields;

                fields["name"] = [&]() {
                    if (!config.getNestedBool("detailed_graphics_card", "fields.name.show", true)) return;
                    ostringstream ss;
                    ss << config.getNestedColor("detailed_graphics_card", "fields.name.name_prefix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.name.name_prefix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.name.label_color", "")
                       << config.getLabel("detailed_graphics_card", "fields.name.label", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.name.label_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.name.label_suffix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.name.value_color", "")
                       << g.gpu_name << r
                       << config.getNestedColor("detailed_graphics_card", "fields.name.value_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.name.value_suffix", "") << r;
                    lp.push(ss.str());
                };

                fields["memory"] = [&]() {
                    if (!config.getNestedBool("detailed_graphics_card", "fields.memory.show", true)) return;
                    ostringstream ss;
                    ss << config.getNestedColor("detailed_graphics_card", "fields.memory.memory_prefix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.memory.memory_prefix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.memory.label_color", "")
                       << config.getLabel("detailed_graphics_card", "fields.memory.label", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.memory.label_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.memory.label_suffix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.memory.value_color", "")
                       << g.gpu_memory << r
                       << config.getNestedColor("detailed_graphics_card", "fields.memory.value_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.memory.value_suffix", "") << r;
                    lp.push(ss.str());
                };

                fields["usage"] = [&]() {
                    if (!config.getNestedBool("detailed_graphics_card", "fields.usage.show", true)) return;
                    ostringstream ss;
                    ss << config.getNestedColor("detailed_graphics_card", "fields.usage.usage_prefix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.usage.usage_prefix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.usage.label_color", "")
                       << config.getLabel("detailed_graphics_card", "fields.usage.label", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.usage.label_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.usage.label_suffix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.usage.value_color", "")
                       << g.gpu_usage << r
                       << config.getNestedColor("detailed_graphics_card", "fields.usage.value_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.usage.value_suffix", "%") << r;
                    lp.push(ss.str());
                };

                fields["vendor"] = [&]() {
                    if (!config.getNestedBool("detailed_graphics_card", "fields.vendor.show", true)) return;
                    ostringstream ss;
                    ss << config.getNestedColor("detailed_graphics_card", "fields.vendor.vendor_prefix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.vendor.vendor_prefix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.vendor.label_color", "")
                       << config.getLabel("detailed_graphics_card", "fields.vendor.label", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.vendor.label_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.vendor.label_suffix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.vendor.value_color", "")
                       << g.gpu_vendor << r
                       << config.getNestedColor("detailed_graphics_card", "fields.vendor.value_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.vendor.value_suffix", "") << r;
                    lp.push(ss.str());
                };

                fields["driver"] = [&]() {
                    if (!config.getNestedBool("detailed_graphics_card", "fields.driver.show", true)) return;
                    ostringstream ss;
                    ss << config.getNestedColor("detailed_graphics_card", "fields.driver.driver_prefix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.driver.driver_prefix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.driver.label_color", "")
                       << config.getLabel("detailed_graphics_card", "fields.driver.label", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.driver.label_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.driver.label_suffix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.driver.value_color", "")
                       << g.gpu_driver_version << r
                       << config.getNestedColor("detailed_graphics_card", "fields.driver.value_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.driver.value_suffix", "") << r;
                    lp.push(ss.str());
                };

                fields["temperature"] = [&]() {
                    if (!config.getNestedBool("detailed_graphics_card", "fields.temperature.show", true)) return;
                    ostringstream ss;
                    ss << config.getNestedColor("detailed_graphics_card", "fields.temperature.temperature_prefix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.temperature.temperature_prefix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.temperature.label_color", "")
                       << config.getLabel("detailed_graphics_card", "fields.temperature.label", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.temperature.label_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.temperature.label_suffix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.temperature.value_color", "")
                       << g.gpu_temperature << r
                       << config.getNestedColor("detailed_graphics_card", "fields.temperature.value_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.temperature.value_suffix", " C") << r;
                    lp.push(ss.str());
                };

                fields["cores"] = [&]() {
                    if (!config.getNestedBool("detailed_graphics_card", "fields.cores.show", true)) return;
                    ostringstream ss;
                    ss << config.getNestedColor("detailed_graphics_card", "fields.cores.cores_prefix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.cores.cores_prefix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.cores.label_color", "")
                       << config.getLabel("detailed_graphics_card", "fields.cores.label", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.cores.label_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.cores.label_suffix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "fields.cores.value_color", "")
                       << g.gpu_core_count << r
                       << config.getNestedColor("detailed_graphics_card", "fields.cores.value_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "fields.cores.value_suffix", "") << r;
                    lp.push(ss.str());
                };

                // ---- Run fields in the order JSON specifies ----
                static const std::vector<std::string> defaultGpuFieldOrder =
                    {"name", "memory", "usage", "vendor", "driver", "temperature", "cores"};
                auto gpuFieldOrder = config.getStringArray("detailed_graphics_card", "order", defaultGpuFieldOrder);

                for (const auto& key : gpuFieldOrder) {
                    auto it = fields.find(key);
                    if (it != fields.end()) it->second();
                }
            }
        }

        //   PRIMARY GPU DETAILS  (toggle via "show_primary_gpu")
        //   true  -> print Primary GPU Details (original behaviour)
        //   false -> skip the primary block entirely
        if (config.getNestedBool("detailed_graphics_card", "show_primary_gpu", true)) {

            auto primary = detailed_gpu_info.primary_gpu_info();

            if (config.getNestedBool("detailed_graphics_card", "primary_header.show", true)) {

                ostringstream ss;
                ss << config.getNestedColor("detailed_graphics_card", "primary_header.prefix_color", "")
                   << config.getPrefix("detailed_graphics_card", "primary_header.prefix", "") << r
                   << config.getNestedColor("detailed_graphics_card", "primary_header.text_color", "")
                   << config.getLabel("detailed_graphics_card", "primary_header.text", "") << r
                   << config.getNestedColor("detailed_graphics_card", "primary_header.suffix_color", "")
                   << config.getPrefix("detailed_graphics_card", "primary_header.suffix", "") << r;
                lp.push(ss.str());

                // ---- Register each orderable primary field as a named lambda ----
                std::map<std::string, std::function<void()>> primaryFields;

                primaryFields["name"] = [&]() {
                    if (!config.getNestedBool("detailed_graphics_card", "primary_fields.name.show", true)) return;
                    ostringstream ss;
                    ss << config.getNestedColor("detailed_graphics_card", "primary_fields.name.name_prefix_color", "")
                       << config.getPrefix("detailed_graphics_card", "primary_fields.name.name_prefix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "primary_fields.name.label_color", "")
                       << config.getLabel("detailed_graphics_card", "primary_fields.name.label", "") << r
                       << config.getNestedColor("detailed_graphics_card", "primary_fields.name.label_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "primary_fields.name.label_suffix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "primary_fields.name.value_color", "")
                       << primary.name << r
                       << config.getNestedColor("detailed_graphics_card", "primary_fields.name.value_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "primary_fields.name.value_suffix", "") << r;
                    lp.push(ss.str());
                };

                primaryFields["vram"] = [&]() {
                    if (!config.getNestedBool("detailed_graphics_card", "primary_fields.vram.show", true)) return;
                    ostringstream ss;
                    ss << config.getNestedColor("detailed_graphics_card", "primary_fields.vram.vram_prefix_color", "")
                       << config.getPrefix("detailed_graphics_card", "primary_fields.vram.vram_prefix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "primary_fields.vram.label_color", "")
                       << config.getLabel("detailed_graphics_card", "primary_fields.vram.label", "") << r
                       << config.getNestedColor("detailed_graphics_card", "primary_fields.vram.label_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "primary_fields.vram.label_suffix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "primary_fields.vram.value_color", "")
                       << primary.vram_gb << r
                       << config.getNestedColor("detailed_graphics_card", "primary_fields.vram.value_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "primary_fields.vram.value_suffix", " GiB") << r;
                    lp.push(ss.str());
                };

                primaryFields["freq"] = [&]() {
                    if (!config.getNestedBool("detailed_graphics_card", "primary_fields.freq.show", true)) return;
                    ostringstream ss;
                    ss << config.getNestedColor("detailed_graphics_card", "primary_fields.freq.freq_prefix_color", "")
                       << config.getPrefix("detailed_graphics_card", "primary_fields.freq.freq_prefix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "primary_fields.freq.label_color", "")
                       << config.getLabel("detailed_graphics_card", "primary_fields.freq.label", "") << r
                       << config.getNestedColor("detailed_graphics_card", "primary_fields.freq.label_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "primary_fields.freq.label_suffix", "") << r
                       << config.getNestedColor("detailed_graphics_card", "primary_fields.freq.value_color", "")
                       << primary.frequency_ghz << r
                       << config.getNestedColor("detailed_graphics_card", "primary_fields.freq.value_suffix_color", "")
                       << config.getPrefix("detailed_graphics_card", "primary_fields.freq.value_suffix", " GHz") << r;
                    lp.push(ss.str());
                };

                // ---- Run primary fields in the order JSON specifies ----
                static const std::vector<std::string> defaultPrimaryOrder =
                    {"name", "vram", "freq"};
                auto primaryOrder = config.getStringArray("detailed_graphics_card", "primary_order", defaultPrimaryOrder);

                for (const auto& key : primaryOrder) {
                    auto it = primaryFields.find(key);
                    if (it != primaryFields.end()) it->second();
                }
            }
        }
    }
};


//   ██████╗ ██╗███████╗██████╗ ██╗      █████╗ ██╗   ██╗
//   ██╔══██╗██║██╔════╝██╔══██╗██║     ██╔══██╗╚██╗ ██╔╝
//   ██║  ██║██║███████╗██████╔╝██║     ███████║ ╚████╔╝ 
//   ██║  ██║██║     ██ ██╗     ██║     ██╔══██║  ╚██╔╝  
//   ██████╔╝██║███████╗██║     ███████╗██║  ██║   ██║   
//   ╚═════╝ ╚═╝╚══════╝╚═╝     ╚══════╝╚═╝  ╚═╝   ╚═╝   
//                      D E T A I L E D   D I S P L A Y
//  Displays comprehensive monitor information:
//  • Display Banner      - Index number with formatted header
//  • Display Name        - Manufacturer and model
//  • Applied Resolution  - Current resolution @ refresh rate
//  • Native Resolution   - Maximum native resolution
//  • Aspect Ratio        - Width-to-height ratio
//  • Scaling             - DPI scaling percentage
//  • Upscale             - Upscaling multiplier
//  • DSR / VSR           - Dynamic Super Resolution status

sections["detailed_display_monitor"] = [&]() {
    if (!config.isEnabled("detailed_display_monitor")) return;
    
    // line spacing json driven
    int spacing = config.getNestedInt("detailed_display_monitor","top_line_spacing",0);
    for (int n = 0; n < spacing; n++) {lp.push("");}

    const auto& screens = di.getScreens();

    for (size_t i = 0; i < screens.size(); ++i) {
        const auto& s = screens[i];

        // ---------- Display Banner (per-display header, stays outside the order) ----------
        if (config.getNestedBool("detailed_display_monitor", "banner.show", true)) {
            ostringstream ss;
            ss << config.getNestedColor("detailed_display_monitor", "banner.prefix_color", "")
               << config.getPrefix("detailed_display_monitor", "banner.prefix", "") << r
               << config.getNestedColor("detailed_display_monitor", "banner.text_color", "")
               << config.getLabel("detailed_display_monitor", "banner.text", "")
               << config.getNestedColor("detailed_display_monitor", "banner.index_color", "")
               << (i + 1) << " " << r
               << config.getNestedColor("detailed_display_monitor", "banner.suffix_color", "")
               << config.getPrefix("detailed_display_monitor", "banner.suffix", "") << r;
            lp.push(ss.str());
        }

        // ---- Register each orderable field as a named lambda ----
        std::map<std::string, std::function<void()>> fields;

        // ---------- Name ----------
        fields["name"] = [&]() {
            if (!config.getNestedBool("detailed_display_monitor", "fields.name.show", true)) return;
            ostringstream ss;
            ss << config.getNestedColor("detailed_display_monitor", "fields.name.name_prefix_color", "")
               << config.getPrefix("detailed_display_monitor", "fields.name.name_prefix", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.name.label_color", "")
               << config.getLabel("detailed_display_monitor", "fields.name.label", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.name.label_suffix_color", "")
               << config.getLabel("detailed_display_monitor", "fields.name.label_suffix", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.name.value_color", "")
               << s.name << r
               << config.getNestedColor("detailed_display_monitor", "fields.name.value_suffix_color", "")
               << config.getLabel("detailed_display_monitor", "fields.name.value_suffix", "") << r;
            lp.push(ss.str());
        };

        // ---------- Applied Resolution ----------
        fields["applied_resolution"] = [&]() {
            if (!config.getNestedBool("detailed_display_monitor", "fields.applied_resolution.show", true)) return;
            ostringstream ss;
            ss << config.getNestedColor("detailed_display_monitor", "fields.applied_resolution.applied_resolution_prefix_color", "")
               << config.getPrefix("detailed_display_monitor", "fields.applied_resolution.applied_resolution_prefix", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.applied_resolution.label_color", "")
               << config.getLabel("detailed_display_monitor", "fields.applied_resolution.label", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.applied_resolution.label_suffix_color", "")
               << config.getLabel("detailed_display_monitor", "fields.applied_resolution.label_suffix", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.applied_resolution.value_color", "")
               << s.current_width
               << config.getNestedColor("detailed_display_monitor", "fields.applied_resolution.x_color", "")
               << config.getLabel("detailed_display_monitor", "fields.applied_resolution.x_symbol", "x") << r
               << config.getNestedColor("detailed_display_monitor", "fields.applied_resolution.value_color", "")
               << s.current_height
               << config.getNestedColor("detailed_display_monitor", "fields.applied_resolution.at_symbol_color", "")
               << config.getLabel("detailed_display_monitor", "fields.applied_resolution.at_symbol", " @") << r
               << config.getNestedColor("detailed_display_monitor", "fields.applied_resolution.value_color", "")
               << s.refresh_rate
               << config.getNestedColor("detailed_display_monitor", "fields.applied_resolution.hz_color", "")
               << config.getLabel("detailed_display_monitor", "fields.applied_resolution.hz_symbol", "Hz") << r
               << config.getNestedColor("detailed_display_monitor", "fields.applied_resolution.value_suffix_color", "")
               << config.getLabel("detailed_display_monitor", "fields.applied_resolution.value_suffix", "") << r;
            lp.push(ss.str());
        };

        // ---------- Native Resolution ----------
        fields["native_resolution"] = [&]() {
            if (!config.getNestedBool("detailed_display_monitor", "fields.native_resolution.show", true)) return;
            ostringstream ss;
            ss << config.getNestedColor("detailed_display_monitor", "fields.native_resolution.native_resolution_prefix_color", "")
               << config.getPrefix("detailed_display_monitor", "fields.native_resolution.native_resolution_prefix", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.native_resolution.label_color", "")
               << config.getLabel("detailed_display_monitor", "fields.native_resolution.label", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.native_resolution.label_suffix_color", "")
               << config.getLabel("detailed_display_monitor", "fields.native_resolution.label_suffix", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.native_resolution.value_color", "")
               << s.native_resolution << r
               << config.getNestedColor("detailed_display_monitor", "fields.native_resolution.value_suffix_color", "")
               << config.getLabel("detailed_display_monitor", "fields.native_resolution.value_suffix", "") << r;
            lp.push(ss.str());
        };

        // ---------- Aspect Ratio ----------
        fields["aspect_ratio"] = [&]() {
            if (!config.getNestedBool("detailed_display_monitor", "fields.aspect_ratio.show", true)) return;
            ostringstream ss;
            ss << config.getNestedColor("detailed_display_monitor", "fields.aspect_ratio.aspect_ratio_prefix_color", "")
               << config.getPrefix("detailed_display_monitor", "fields.aspect_ratio.aspect_ratio_prefix", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.aspect_ratio.label_color", "")
               << config.getLabel("detailed_display_monitor", "fields.aspect_ratio.label", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.aspect_ratio.label_suffix_color", "")
               << config.getLabel("detailed_display_monitor", "fields.aspect_ratio.label_suffix", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.aspect_ratio.value_color", "")
               << s.aspect_ratio << r
               << config.getNestedColor("detailed_display_monitor", "fields.aspect_ratio.value_suffix_color", "")
               << config.getLabel("detailed_display_monitor", "fields.aspect_ratio.value_suffix", "") << r;
            lp.push(ss.str());
        };

        // ---------- Scaling ----------
        fields["scaling"] = [&]() {
            if (!config.getNestedBool("detailed_display_monitor", "fields.scaling.show", true)) return;
            ostringstream ss;
            ss << config.getNestedColor("detailed_display_monitor", "fields.scaling.scaling_prefix_color", "")
               << config.getPrefix("detailed_display_monitor", "fields.scaling.scaling_prefix", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.scaling.label_color", "")
               << config.getLabel("detailed_display_monitor", "fields.scaling.label", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.scaling.label_suffix_color", "")
               << config.getLabel("detailed_display_monitor", "fields.scaling.label_suffix", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.scaling.value_color", "")
               << s.scale_percent
               << config.getNestedColor("detailed_display_monitor", "fields.scaling.percent_color", "")
               << config.getLabel("detailed_display_monitor", "fields.scaling.percent_symbol", "%") << r
               << config.getNestedColor("detailed_display_monitor", "fields.scaling.value_suffix_color", "")
               << config.getLabel("detailed_display_monitor", "fields.scaling.value_suffix", "") << r;
            lp.push(ss.str());
        };

        // ---------- Upscale ----------
        fields["upscale"] = [&]() {
            if (!config.getNestedBool("detailed_display_monitor", "fields.upscale.show", true)) return;
            ostringstream ss;
            ss << config.getNestedColor("detailed_display_monitor", "fields.upscale.upscale_prefix_color", "")
               << config.getPrefix("detailed_display_monitor", "fields.upscale.upscale_prefix", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.upscale.label_color", "")
               << config.getLabel("detailed_display_monitor", "fields.upscale.label", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.upscale.label_suffix_color", "")
               << config.getLabel("detailed_display_monitor", "fields.upscale.label_suffix", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.upscale.value_color", "")
               << s.upscale << r
               << config.getNestedColor("detailed_display_monitor", "fields.upscale.value_suffix_color", "")
               << config.getLabel("detailed_display_monitor", "fields.upscale.value_suffix", "") << r;
            lp.push(ss.str());
        };

        // ---------- DSR / VSR ----------
        fields["dsr"] = [&]() {
            if (!config.getNestedBool("detailed_display_monitor", "fields.dsr.show", true)) return;
            ostringstream ss;
            ss << config.getNestedColor("detailed_display_monitor", "fields.dsr.dsr_prefix_color", "")
               << config.getPrefix("detailed_display_monitor", "fields.dsr.dsr_prefix", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.dsr.label_color", "")
               << config.getLabel("detailed_display_monitor", "fields.dsr.label", "") << r
               << config.getNestedColor("detailed_display_monitor", "fields.dsr.label_suffix_color", "")
               << config.getLabel("detailed_display_monitor", "fields.dsr.label_suffix", "") << r
               << config.getNestedColor(
                    "detailed_display_monitor",
                    s.dsr_enabled ? "fields.dsr.enabled_color" : "fields.dsr.disabled_color",
                    ""
                  )
               << config.getLabel(
                    "detailed_display_monitor",
                    s.dsr_enabled ? "fields.dsr.enabled_text" : "fields.dsr.disabled_text",
                    s.dsr_enabled ? "Enabled" : "Disabled"
                  ) << r
               << config.getNestedColor("detailed_display_monitor", "fields.dsr.brackets_color", "")
               << config.getLabel("detailed_display_monitor", "fields.dsr.bracket_open", " (") << r
               << config.getNestedColor("detailed_display_monitor", "fields.dsr.type_color", "")
               << s.dsr_type
               << config.getNestedColor("detailed_display_monitor", "fields.dsr.brackets_color", "")
               << config.getLabel("detailed_display_monitor", "fields.dsr.bracket_close", ")") << r
               << config.getNestedColor("detailed_display_monitor", "fields.dsr.value_suffix_color", "")
               << config.getLabel("detailed_display_monitor", "fields.dsr.value_suffix", "") << r;
            lp.push(ss.str());
        };

        // ---- Run fields in the order JSON specifies ----
        // Each field prints its own line, so this only controls sequence,
        // not inter-field spacing (matching the pattern used by
        // detailed_processor, detailed_operating_system, etc.).
        static const std::vector<std::string> defaultOrder =
            {"name", "applied_resolution", "native_resolution", "aspect_ratio", "scaling", "upscale", "dsr"};
        auto order = config.getStringArray("detailed_display_monitor", "order", defaultOrder);

        for (const auto& key : order) {
            auto it = fields.find(key);
            if (it != fields.end()) it->second();
        }
    }
};


//  ██████╗ ██╗ ██████╗ ███████╗    ██╗███╗   ██╗███████╗ ██████╗ 
//  ██╔══██╗██║██╔═══██╗██╔════╝    ██║████╗  ██║██╔════╝██╔═══██╗
//  ██████╔╝██║██║   ██║███████╗    ██║██╔██╗ ██║█████╗  ██║   ██║
//  ██╔══██╗██║██║   ██║╚════██║    ██║██║╚██╗██║██╔══╝  ██║   ██║
//  ██████╔╝██║╚██████╔╝███████║    ██║██║ ╚████║██║     ╚██████╔╝
//  ╚═════╝ ╚═╝ ╚═════╝ ╚══════╝    ╚═╝╚═╝  ╚═══╝╚═╝      ╚═════╝ 
//              D E T A I L E D   B I O S   &   M O T H E R B O A R D
//  This section displays comprehensive BIOS and motherboard information:
//  1. Bios Vendor           - Manufacturer of the system BIOS/UEFI
//  2. Bios Version          - Installed BIOS/UEFI version string
//  3. Bios Date             - Release date of the installed BIOS
//  4. Motherboard Model     - Model identifier of the motherboard
//  5. Motherboard Manufacturer - Motherboard vendor/brand
//  All labels, values, colors, prefixes, and toggles are fully JSON-driven
//  via the "detailed_bios_and_motherboard" config block (aliased as "detailed_bios_and_motherboard").
//
//  Output Example:
//  #- BIOS & Motherboard Info ----------------------------------------#
//  ~ Bios Vendor             : American Megatrends Inc.
//  ~ Bios Version            : F5
//  ~ Bios Date               : 2024-03-12
//  ~ Motherboard Model       : ROG STRIX B650E-F
//  ~ Motherboard Manufacturer: ASUSTeK COMPUTER INC.
sections["detailed_bios_and_motherboard"] = [&]() {
    if (!config.isEnabled("detailed_bios_and_motherboard")) return;

    // line spacing json driven
    int spacing = config.getNestedInt("detailed_bios_and_motherboard","top_line_spacing",0);
    for (int n = 0; n < spacing; n++) {lp.push("");}

    const string sec = "detailed_bios_and_motherboard";

    // ---------- HEADER (stays outside the order) ----------
    if (config.getNestedBool(sec, "header.show", true)) {
        ostringstream ss;
        ss << config.getNestedColor(sec, "header.prefix_color", "") << config.getPrefix(sec, "header.prefix", "") << r
           << config.getNestedColor(sec, "header.text_color", "")   << config.getLabel(sec, "header.text", "")     << r
           << config.getNestedColor(sec, "header.suffix_color", "") << config.getPrefix(sec, "header.suffix", "")  << r;
        lp.push(ss.str());
    }

    // Generic field printer: fields.<key>.{<key>_prefix, label, label_suffix, value_suffix} + colors
    auto field = [&](const string& key, const string& value) {
        if (!config.getNestedBool(sec, "fields." + key + ".show", true)) return;

        ostringstream ss;
        ss << config.getNestedColor(sec, "fields." + key + "." + key + "_prefix_color", "")
           << config.getPrefix(sec, "fields." + key + "." + key + "_prefix", "") << r

           << config.getNestedColor(sec, "fields." + key + ".label_color", "")
           << config.getLabel(sec, "fields." + key + ".label", "") << r

           << config.getNestedColor(sec, "fields." + key + ".label_suffix_color", "")
           << config.getLabel(sec, "fields." + key + ".label_suffix", "") << r

           << config.getNestedColor(sec, "fields." + key + ".value_color", "")
           << value << r

           << config.getNestedColor(sec, "fields." + key + ".value_suffix_color", "")
           << config.getLabel(sec, "fields." + key + ".value_suffix", "") << r;

        lp.push(ss.str());
    };

    // ---- Register each orderable field as a named lambda ----
    std::map<std::string, std::function<void()>> fields;

    fields["bios_vendor"]     = [&]() { field("bios_vendor",     sys.get_bios_vendor()); };
    fields["bios_version"]    = [&]() { field("bios_version",    sys.get_bios_version()); };
    fields["bios_date"]       = [&]() { field("bios_date",       sys.get_bios_date()); };
    fields["mb_model"]        = [&]() { field("mb_model",        sys.get_motherboard_model()); };
    fields["mb_manufacturer"] = [&]() { field("mb_manufacturer", sys.get_motherboard_manufacturer()); };

    // ---- Run fields in the order JSON specifies ----
    // Each field prints its own line via lp.push(...), so this only
    // controls sequence — matching the pattern used by
    // detailed_processor, detailed_operating_system, etc.
    static const std::vector<std::string> defaultOrder =
        {"bios_vendor", "bios_version", "bios_date", "mb_model", "mb_manufacturer"};
    auto order = config.getStringArray(sec, "order", defaultOrder);

    for (const auto& key : order) {
        auto it = fields.find(key);
        if (it != fields.end()) it->second();
    }
};

//  ██╗   ██╗███████╗███████╗██████╗     ██╗███╗   ██╗███████╗ ██████╗ 
//  ██║   ██║██╔════╝██╔════╝██╔══██╗    ██║████╗  ██║██╔════╝██╔═══██╗
//  ██║   ██║███████╗█████╗  ██████╔╝    ██║██╔██╗ ██║█████╗  ██║   ██║
//  ██║   ██║╚════██║██╔══╝  ██╔══██╗    ██║██║╚██╗██║██╔══╝  ██║   ██║
//  ╚██████╔╝███████║███████╗██║  ██║    ██║██║ ╚████║██║     ╚██████╔╝
//   ╚═════╝ ╚══════╝╚══════╝╚═╝  ╚═╝    ╚═╝╚═╝  ╚═══╝╚═╝      ╚═════╝ 
//                      D E T A I L E D   U S E R   A C C O U N T
//  This section displays comprehensive user account information:
//  1. Username           - The currently logged-in user's account name
//  2. Computer Name      - The hostname of the machine
//  3. Domain             - The Windows domain or workgroup the PC belongs to
//  All labels, values, colors, prefixes, and toggles are fully JSON-driven
//  via the "detailed_user_account" config block (aliased as "detailed_user_account").
//
//  Output Example:
//  #- User Info ------------------------------------------------------#
//  ~ Username              : JohnDoe
//  ~ Computer Name         : DESKTOP-4X9K2P1
//  ~ Domain                : WORKGROUP

sections["detailed_user_account"] = [&]() {
    if (!config.isEnabled("detailed_user_account")) return;

    // line spacing json driven
    int spacing = config.getNestedInt("detailed_user_account","top_line_spacing",0);
    for (int n = 0; n < spacing; n++) {lp.push("");}

    const string sec = "detailed_user_account";

    // ---------- HEADER (stays outside the order) ----------
    if (config.getNestedBool(sec, "header.show", true)) {
        ostringstream ss;
        ss << config.getNestedColor(sec, "header.prefix_color", "") << config.getPrefix(sec, "header.prefix", "") << r
           << config.getNestedColor(sec, "header.text_color", "")   << config.getLabel(sec, "header.text", "")     << r
           << config.getNestedColor(sec, "header.suffix_color", "") << config.getPrefix(sec, "header.suffix", "")  << r;
        lp.push(ss.str());
    }

    // Generic field printer: fields.<key>.{<pfxKey>_prefix, label, label_suffix, value_suffix} + colors
    auto field = [&](const string& key, const string& pfxKey, const string& value) {
        if (!config.getNestedBool(sec, "fields." + key + ".show", true)) return;

        ostringstream ss;
        ss << config.getNestedColor(sec, "fields." + key + "." + pfxKey + "_prefix_color", "")
           << config.getPrefix(sec, "fields." + key + "." + pfxKey + "_prefix", "") << r

           << config.getNestedColor(sec, "fields." + key + ".label_color", "")
           << config.getLabel(sec, "fields." + key + ".label", "") << r

           << config.getNestedColor(sec, "fields." + key + ".label_suffix_color", "")
           << config.getPrefix(sec, "fields." + key + ".label_suffix", "") << r

           << config.getNestedColor(sec, "fields." + key + ".value_color", "")
           << value << r

           << config.getNestedColor(sec, "fields." + key + ".value_suffix_color", "")
           << config.getPrefix(sec, "fields." + key + ".value_suffix", "") << r;

        lp.push(ss.str());
    };

    // ---- Register each orderable field as a named lambda ----
    std::map<std::string, std::function<void()>> fields;

    fields["username"]      = [&]() { field("username",      "username",      user.get_username()); };
    fields["computer_name"] = [&]() { field("computer_name", "computer_name", user.get_computer_name()); };
    fields["domain"]        = [&]() { field("domain",        "domain",        user.get_domain_name()); };

    // ---- Run fields in the order JSON specifies ----
    static const std::vector<std::string> defaultOrder =
        {"username", "computer_name", "domain"};
    auto order = config.getStringArray(sec, "order", defaultOrder);

    for (const auto& key : order) {
        auto it = fields.find(key);
        if (it != fields.end()) it->second();
    }
};

//  ██████╗ ███████╗██████╗ ███████╗ ██████╗ ██████╗ ███╗   ███╗ █████╗ ███╗   ██╗ ██████╗███████╗
//  ██╔══██╗██╔════╝██╔══██╗██╔════╝██╔═══██╗██╔══██╗████╗ ████║██╔══██╗████╗  ██║██╔════╝██╔════╝
//  ██████╔╝█████╗  ██████╔╝█████╗  ██║   ██║██████╔╝██╔████╔██║███████║██╔██╗ ██║██║     █████╗  
//  ██╔═══╝ ██╔══╝  ██╔══██╗██╔══╝  ██║   ██║██╔══██╗██║╚██╔╝██║██╔══██║██║╚██╗██║██║     ██╔══╝  
//  ██║     ███████╗██║  ██║██║     ╚██████╔╝██║  ██║██║ ╚═╝ ██║██║  ██║██║ ╚████║╚██████╗███████╗
//  ╚═╝     ╚══════╝╚═╝  ╚═╝╚═╝      ╚═════╝ ╚═╝  ╚═╝╚═╝     ╚═╝╚═╝  ╚═╝╚═╝  ╚═══╝ ╚═════╝╚══════╝
//                       D E T A I L E D   P E R F O R M A N C E
//  This section displays real-time system performance metrics:
//  1. System Uptime      - Time elapsed since the last system boot
//  2. CPU Usage          - Current processor utilization percentage
//  3. RAM Usage           - Current memory utilization percentage
//  4. Disk Usage          - Current storage utilization percentage
//  5. GPU Usage           - Current graphics card utilization percentage
//  All labels, values, colors, prefixes, and toggles are fully JSON-driven
//  via the "detailed_resource_usage" config block (aliased as "detailed_resource_usage").
//
//  Output Example:
//  #- Performance Info -----------------------------------------------#
//  ~ System Uptime          : 3d 4h 12m
//  ~ CPU Usage              : 12%
//  ~ RAM Usage              : 47%
//  ~ Disk Usage             : 68%
//  ~ GPU Usage              : 8%
// Performance Info (JSON Driven)
sections["detailed_resource_usage"] = [&]() {
    if (!config.isEnabled("detailed_resource_usage")) return;

    // line spacing json driven
    int spacing = config.getNestedInt("detailed_resource_usage","top_line_spacing",0);
    for (int n = 0; n < spacing; n++) {lp.push("");}

    const string sec = "detailed_resource_usage";

    // ---------- HEADER (stays outside the order) ----------
    if (config.getNestedBool(sec, "header.show", true)) {
        ostringstream ss;
        ss << config.getNestedColor(sec, "header.prefix_color", "") << config.getLabel(sec, "header.prefix", "") << r
           << config.getNestedColor(sec, "header.text_color", "")   << config.getLabel(sec, "header.text", "")   << r
           << config.getNestedColor(sec, "header.suffix_color", "") << config.getLabel(sec, "header.suffix", "") << r;
        lp.push(ss.str());
    }

    // Generic plain field: fields.<key>.{<key>_prefix, label, label_suffix, value_suffix} + colors
    // (used by fields with no visualizer bar, e.g. uptime)
    auto field = [&](const string& key, const string& value) {
        if (!config.getNestedBool(sec, "fields." + key + ".show", true)) return;

        ostringstream ss;
        ss << config.getNestedColor(sec, "fields." + key + "." + key + "_prefix_color", "")
           << config.getLabel(sec, "fields." + key + "." + key + "_prefix", "") << r

           << config.getNestedColor(sec, "fields." + key + ".label_color", "")
           << config.getLabel(sec, "fields." + key + ".label", "") << r

           << config.getNestedColor(sec, "fields." + key + ".label_suffix_color", "")
           << config.getLabel(sec, "fields." + key + ".label_suffix", "") << r

           << config.getNestedColor(sec, "fields." + key + ".value_color", "")
           << value << r

           << config.getNestedColor(sec, "fields." + key + ".value_suffix_color", "")
           << config.getLabel(sec, "fields." + key + ".value_suffix", "") << r;

        lp.push(ss.str());
    };

    // Generic usage field: same shape as field(), but inserts a visualizer bar
    // before the value, and zero-pads the value to 2 digits (e.g. 8 -> "08").
    auto usageField = [&](const string& key, float percent) {
        if (!config.getNestedBool(sec, "fields." + key + ".show", true)) return;

        std::string bar = makeVisualizer(percent, config, sec, key);

        ostringstream ss;
        ss << config.getNestedColor(sec, "fields." + key + "." + key + "_prefix_color", "")
           << config.getLabel(sec, "fields." + key + "." + key + "_prefix", "") << r

           << config.getNestedColor(sec, "fields." + key + ".label_color", "")
           << config.getLabel(sec, "fields." + key + ".label", "") << r

           << config.getNestedColor(sec, "fields." + key + ".label_suffix_color", "")
           << config.getLabel(sec, "fields." + key + ".label_suffix", "") << r;

        if (!bar.empty())
            ss << bar << " ";

        ss << config.getNestedColor(sec, "fields." + key + ".value_color", "")
           << setw(2) << setfill(' ') << static_cast<int>(percent)
           << config.getNestedColor(sec, "fields." + key + ".value_suffix_color", "")
           << config.getLabel(sec, "fields." + key + ".value_suffix", "") << r;

        lp.push(ss.str());
    };

    // ---- Register each orderable field as a named lambda ----
    std::map<std::string, std::function<void()>> fields;

    fields["uptime"]     = [&]() { field("uptime", perf.get_system_uptime()); };
    fields["cpu_usage"]  = [&]() { usageField("cpu_usage",  perf.get_cpu_usage_percent()); };
    fields["ram_usage"]  = [&]() { usageField("ram_usage",  perf.get_ram_usage_percent()); };
    fields["disk_usage"] = [&]() { usageField("disk_usage", perf.get_disk_usage_percent()); };
    fields["gpu_usage"]  = [&]() { usageField("gpu_usage",  perf.get_gpu_usage_percent()); };

    // ---- Run fields in the order JSON specifies ----
    static const std::vector<std::string> defaultOrder =
        {"uptime", "cpu_usage", "ram_usage", "disk_usage", "gpu_usage"};
    auto order = config.getStringArray(sec, "order", defaultOrder);

    for (const auto& key : order) {
        auto it = fields.find(key);
        if (it != fields.end()) it->second();
    }
};

//   █████╗ ██╗   ██╗██████╗ ██╗ ██████╗     █████╗     ██████╗  ██████╗ ██╗    ██╗███████╗██████╗ 
//  ██╔══██╗██║   ██║██╔══██╗██║██╔═══██╗   ██╔══██╗    ██╔══██╗██╔═══██╗██║    ██║██╔════╝██╔══██╗
//  ███████║██║   ██║██║  ██║██║██║   ██║   ███████║    ██████╔╝██║   ██║██║ █╗ ██║█████╗  ██████╔╝
//  ██╔══██║██║   ██║██║  ██║██║██║   ██║   ██╔══██║    ██╔═══╝ ██║   ██║██║███╗██║██╔══╝  ██╔══██╗
//  ██║  ██║╚██████╔╝██████╔╝██║╚██████╔╝   ██║  ██║    ██║     ╚██████╔╝╚███╔███╔╝███████╗██║  ██║
//  ╚═╝  ╚═╝ ╚═════╝ ╚═════╝ ╚═╝ ╚═════╝    ╚═╝  ╚═╝    ╚═╝      ╚═════╝  ╚══╝╚══╝ ╚══════╝╚═╝  ╚═╝
//                   D E T A I L E D   A U D I O   &   P O W E R
//  This section displays audio device and power/battery information:
//  1. Audio Output Devices - List of active/available playback devices
//  2. Audio Input Devices  - List of active/available recording devices
//  3. Power Status         - Wired connection or battery percentage/charging state
//  All labels, values, colors, prefixes, and toggles are fully JSON-driven
//  via the "detailed_audio_and_power" config block (aliased as "detailed_audio_and_power").
//
//  Output Example:
//  #- Audio Output -----------------------------------------------------#
//  ~ 1 Speakers (Realtek High Definition Audio) (active)
//  #- Audio Input ------------------------------------------------------#
//  ~ 1 Microphone Array (Realtek High Definition Audio) (active)
//  #- Power  -------------------------------------------------------------#
//  ~ Battery powered (87%) (Charging)

// Audio & Power Info (JSON Driven)
sections["detailed_audio_and_power"] = [&]() {
    if (!config.isEnabled("detailed_audio_and_power")) return;

    // line spacing json driven
    int spacing = config.getNestedInt("detailed_audio_and_power","top_line_spacing",0);
    for (int n = 0; n < spacing; n++) {lp.push("");}

    ExtraInfo audio;

    // ---- Register each orderable subsection as a named lambda ----
    std::map<std::string, std::function<void()>> fields;

    // ---------- OUTPUT DEVICES ----------
    fields["output"] = [&]() {
        if (!config.getNestedBool("detailed_audio_and_power", "output.show", true)) return;

        vector<AudioDevice> outputDevices = audio.get_output_devices();

        // line spacing json driven
        int spacing = config.getNestedInt("detailed_audio_and_power","output.top_line_spacing",0);
        for (int n = 0; n < spacing; n++) {lp.push("");}

        ostringstream ss;
        ss << config.getNestedColor("detailed_audio_and_power", "output.header.prefix_color", "")
           << config.getLabel("detailed_audio_and_power", "output.header.prefix", "") << r
           << config.getNestedColor("detailed_audio_and_power", "output.header.text_color", "")
           << config.getLabel("detailed_audio_and_power", "output.header.text", "") << r
           << config.getNestedColor("detailed_audio_and_power", "output.header.suffix_color", "")
           << config.getLabel("detailed_audio_and_power", "output.header.suffix", "") << r;
        lp.push(ss.str());

        int audio_output_device_count = 0;
        for (const auto& device : outputDevices) {
            audio_output_device_count++;
            ostringstream oss;
            oss << config.getNestedColor("detailed_audio_and_power", "output.fields.device.prefix_color", "")
                << config.getLabel("detailed_audio_and_power", "output.fields.device.prefix", "") << r
                << config.getNestedColor("detailed_audio_and_power", "output.fields.device.index_color", "")
                << audio_output_device_count << r << " "
                << config.getNestedColor("detailed_audio_and_power", "output.fields.device.name_color", "")
                << device.name << r
                << config.getNestedColor("detailed_audio_and_power", "output.fields.device.value_suffix_color", "")
                << config.getLabel("detailed_audio_and_power", "output.fields.device.value_suffix", "") << r;

            if (device.isActive) {
                oss << " " << config.getNestedColor("detailed_audio_and_power", "output.fields.device.active_label_color", "")
                    << config.getLabel("detailed_audio_and_power", "output.fields.device.active_label", "") << r;
            }
            lp.push(oss.str());
        }
    };

    // ---------- INPUT DEVICES ----------
    fields["input"] = [&]() {
        if (!config.getNestedBool("detailed_audio_and_power", "input.show", true)) return;

        vector<AudioDevice> inputDevices = audio.get_input_devices();

        // line spacing json driven
        int spacing = config.getNestedInt("detailed_audio_and_power","input.top_line_spacing",0);
        for (int n = 0; n < spacing; n++) {lp.push("");}

        ostringstream ss;
        ss << config.getNestedColor("detailed_audio_and_power", "input.header.prefix_color", "")
           << config.getLabel("detailed_audio_and_power", "input.header.prefix", "") << r
           << config.getNestedColor("detailed_audio_and_power", "input.header.text_color", "")
           << config.getLabel("detailed_audio_and_power", "input.header.text", "") << r
           << config.getNestedColor("detailed_audio_and_power", "input.header.suffix_color", "")
           << config.getLabel("detailed_audio_and_power", "input.header.suffix", "") << r;
        lp.push(ss.str());

        int audio_input_device_count = 0;
        for (const auto& device : inputDevices) {
            audio_input_device_count++;
            ostringstream oss;
            oss << config.getNestedColor("detailed_audio_and_power", "input.fields.device.prefix_color", "")
                << config.getLabel("detailed_audio_and_power", "input.fields.device.prefix", "") << r
                << config.getNestedColor("detailed_audio_and_power", "input.fields.device.index_color", "")
                << audio_input_device_count << r << " "
                << config.getNestedColor("detailed_audio_and_power", "input.fields.device.name_color", "")
                << device.name << r
                << config.getNestedColor("detailed_audio_and_power", "input.fields.device.value_suffix_color", "")
                << config.getLabel("detailed_audio_and_power", "input.fields.device.value_suffix", "") << r;

            if (device.isActive) {
                oss << " " << config.getNestedColor("detailed_audio_and_power", "input.fields.device.active_label_color", "")
                    << config.getLabel("detailed_audio_and_power", "input.fields.device.active_label", "") << r;
            }
            lp.push(oss.str());
        }
    };

    // ---------- POWER STATUS ----------
    fields["power"] = [&]() {
        if (!config.getNestedBool("detailed_audio_and_power", "power.show", true)) return;

        // line spacing json driven
        int spacing = config.getNestedInt("detailed_audio_and_power","power.top_line_spacing",0);
        for (int n = 0; n < spacing; n++) {lp.push("");}

        PowerStatus power = audio.get_power_status();

        ostringstream ss;
        ss << config.getNestedColor("detailed_audio_and_power", "power.header.prefix_color", "")
           << config.getLabel("detailed_audio_and_power", "power.header.prefix", "") << r
           << config.getNestedColor("detailed_audio_and_power", "power.header.text_color", "")
           << config.getLabel("detailed_audio_and_power", "power.header.text", "") << r
           << config.getNestedColor("detailed_audio_and_power", "power.header.suffix_color", "")
           << config.getLabel("detailed_audio_and_power", "power.header.suffix", "") << r;
        lp.push(ss.str());

        ostringstream ossPower;
        if (!power.hasBattery) {
            ossPower << config.getNestedColor("detailed_audio_and_power", "power.fields.wired.brackets_color", "")
                      << config.getLabel("detailed_audio_and_power", "power.fields.wired.bracket_open", "") << r
                      << config.getNestedColor("detailed_audio_and_power", "power.fields.wired.text_color", "")
                      << config.getLabel("detailed_audio_and_power", "power.fields.wired.text", "") << r
                      << config.getNestedColor("detailed_audio_and_power", "power.fields.wired.value_suffix_color", "")
                      << config.getLabel("detailed_audio_and_power", "power.fields.wired.value_suffix", "") << r
                      << config.getNestedColor("detailed_audio_and_power", "power.fields.wired.brackets_color", "")
                      << config.getLabel("detailed_audio_and_power", "power.fields.wired.bracket_close", "") << r;
        }
        else {
            ossPower << config.getNestedColor("detailed_audio_and_power", "power.fields.battery.prefix_color", "")
                      << config.getLabel("detailed_audio_and_power", "power.fields.battery.prefix", "") << r
                      << config.getNestedColor("detailed_audio_and_power", "power.fields.battery.label_color", "")
                      << config.getLabel("detailed_audio_and_power", "power.fields.battery.label", "") << r
                      << config.getNestedColor("detailed_audio_and_power", "power.fields.battery.label_suffix_color", "")
                      << config.getLabel("detailed_audio_and_power", "power.fields.battery.label_suffix", "") << r
                      << config.getNestedColor("detailed_audio_and_power", "power.fields.battery.brackets_color", "")
                      << config.getLabel("detailed_audio_and_power", "power.fields.battery.bracket_open", "") << r
                      << config.getNestedColor("detailed_audio_and_power", "power.fields.battery.value_color", "")
                      << power.batteryPercent << r
                      << config.getNestedColor("detailed_audio_and_power", "power.fields.battery.value_suffix_color", "")
                      << config.getLabel("detailed_audio_and_power", "power.fields.battery.value_suffix", "") << r
                      << config.getNestedColor("detailed_audio_and_power", "power.fields.battery.brackets_color", "")
                      << config.getLabel("detailed_audio_and_power", "power.fields.battery.bracket_close", "") << r;

            if (power.isCharging) {
                ossPower << " " << config.getNestedColor("detailed_audio_and_power", "power.fields.battery.charging_color", "")
                          << config.getLabel("detailed_audio_and_power", "power.fields.battery.charging_text", "") << r;
            }
            else {
                ossPower << " " << config.getNestedColor("detailed_audio_and_power", "power.fields.battery.not_charging_color", "")
                          << config.getLabel("detailed_audio_and_power", "power.fields.battery.not_charging_text", "") << r;
            }
        }
        lp.push(ossPower.str());
    };

    // ---- Run subsections in the order JSON specifies ----
    // Each subsection prints its own header + device/status lines via
    // lp.push(...), so this only controls sequence — matching the
    // pattern used by detailed_processor, detailed_operating_system, etc.
    static const std::vector<std::string> defaultOrder =
        {"output", "input", "power"};
    auto order = config.getStringArray("detailed_audio_and_power", "order", defaultOrder);

    for (const auto& key : order) {
        auto it = fields.find(key);
        if (it != fields.end()) it->second();
    }
};

// Walk through the section names in the order the JSON "layout" array
// specifies (or the hardcoded default order, if "layout" is missing).
for (const auto& key : config.getLayoutOrder()) {

    // Look up whether a section with this exact name was registered
    // earlier in main() via sections["some_name"] = [&]() { ... };
    auto it = sections.find(key);

    if (it != sections.end()) {
        // Found a match — run that section's lambda now.
        // This is what actually prints the section (header, fields,
        // colors, etc.) to the LivePrinter (lp).
        it->second();
    }
#ifdef _DEBUG
    else {
        // No section is registered under this name — likely a typo
        // in the JSON "layout" array, or a section that was removed
        // from the sections map but left in the JSON.
        // Only warns in debug builds; release builds skip silently
        // so a bad config entry never crashes or interrupts output.
        std::cerr << "Warning: layout entry '" << key
                   << "' does not match any registered section.\n";
    }
#endif
}






    if (viewerMode) {
        cout.rdbuf(savedCoutBuf);                       // stop capturing
        if (videoMode) runVideoViewer(viewerCapture.str(), video, config);
        else           runGifViewer(viewerCapture.str(), gif, config);
        return 0;
    }

    // Print remaining ASCII art lines (if art is taller than info)
    lp.finish();

    cout << endl;

    // GIF ANIMATION LOOP — only runs when GIF mode actually won the
    // priority fallback above and has more than a single frame. Does
    // not touch anything printed by the info sections; it only redraws
    // the same reserved image block repeatedly, using the same relative
    // DECSC/hop/DECRC trick drawGifFrame0IfDue() already used once.
    if (mode == ArtMode::GIF && gif.isLoaded() && gif.getFrameCount() > 1) {
        bool loop = config.getNestedBool("art", "Gif.loop", true);
        double speedMultiplier = 1.0;
        {
            // getNestedInt truncates to int; pull the raw JSON value as
            // a string path fallback would be overkill here — a plain
            // double isn't exposed by ConfigManager, so we read it as
            // an int-friendly approximation via two int reads is wrong
            // for e.g. 0.5. Simplest safe option: treat the configured
            // value as a string and parse it, falling back to 1.0.
            std::string raw = config.getNestedString("art", "Gif.speed_multiplier", "1.0");
            try { speedMultiplier = std::stod(raw); } catch (...) { speedMultiplier = 1.0; }
            if (speedMultiplier <= 0.0) speedMultiplier = 1.0;
        }

        int maxFrames = config.getNestedInt("art", "Gif.max_frames", 0);
        size_t frameLimit = (maxFrames > 0)
            ? std::min((size_t)maxFrames, gif.getFrameCount())
            : gif.getFrameCount();

        int hopAmount = lp.getCursorRow() + 1 - gif.getPaddingUp();
        int leftPad = gif.getPaddingLeft();

        // Animate only if the GIF block is still on screen. Otherwise keep
        // the static frame 0 (same as fastfetch's static logo).
        int reachable = rowsAboveCursorInViewport();
        bool fits = (hopAmount > 0) && (reachable < 0 || hopAmount <= reachable);

        if (fits) do {
            for (size_t f = 0; f < frameLimit; ++f) {
                std::cout << "\0337";
                if (hopAmount > 0) std::cout << "\033[" << hopAmount << "A\r";
                if (leftPad > 0) std::cout << std::string(leftPad, ' ');
                gif.drawFrame(f);
                std::cout << "\0338";
                std::cout.flush();

                int delay = (int)(gif.getFrameDelayMs(f) / speedMultiplier);
                if (delay < 1) delay = 1;
                Sleep((DWORD)delay);
            }
        } while (loop);
    }

    return 0;
}


