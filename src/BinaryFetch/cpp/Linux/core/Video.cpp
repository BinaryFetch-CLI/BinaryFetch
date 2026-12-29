// Video.cpp — Linux implementation. Decodes through ffmpeg/ffprobe:
// the copies built into binaryfetch, otherwise the ones on PATH.
#include "core/Video.h"
#include "core/posix_console.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <algorithm>
#include <sys/ioctl.h>
#include <unistd.h>

struct TerminalVideo::MFState {   // name comes from the shared header
    FILE* pipe = nullptr;
    int fadeMs = 0;
};

static std::string shellQuote(const std::string& s) {
    std::string q = "'";
    for (char c : s) { if (c == '\'') q += "'\\''"; else q += c; }
    return q + "'";
}

std::string bundledTool(const std::string& name);   // bundled_ffmpeg.cpp

// Command for "ffmpeg" or "ffprobe", ready to put in a shell line.
static std::string toolCommand(const char* name) {
    const std::string path = bundledTool(name);
    return path.empty() ? std::string(name) : shellQuote(path);   // else use PATH
}

bool ffmpegAvailable() {
    for (const char* name : {"ffmpeg", "ffprobe"}) {
        const std::string check = "command -v " + std::string(name) + " >/dev/null 2>&1";
        if (bundledTool(name).empty() && std::system(check.c_str()) != 0) return false;
    }
    return true;
}

TerminalVideo::TerminalVideo()
    : rowSpan(0), colSpan(0), paddingUp(0), paddingLeft(0), paddingRight(0),
      cellHeightPx(0), cellWidthPx(0), fps(60), outW(0), outH(0),
      loaded(false), flipVertical(false), mf(new MFState) {}

TerminalVideo::~TerminalVideo() { close(); delete mf; }

void TerminalVideo::setPadding(int up, int left, int right) { paddingUp = up; paddingLeft = left; paddingRight = right; }
int TerminalVideo::getPaddingUp() const { return paddingUp; }
int TerminalVideo::getPaddingLeft() const { return paddingLeft; }
int TerminalVideo::getPaddingRight() const { return paddingRight; }
int TerminalVideo::getRowSpan() const { return rowSpan; }
int TerminalVideo::getColSpan() const { return colSpan; }
bool TerminalVideo::isLoaded() const { return loaded; }
void TerminalVideo::setCellHeightPx(int px) { cellHeightPx = px; }
void TerminalVideo::setCellWidthPx(int px) { cellWidthPx = px; }
void TerminalVideo::setFps(int f) { fps = std::clamp(f, 1, 60); }
int TerminalVideo::getFps() const { return fps; }
void TerminalVideo::setFlipVertical(bool f) { flipVertical = f; }
void TerminalVideo::setFadeInMs(int ms) { mf->fadeMs = std::max(0, ms); }

void TerminalVideo::close() {
    if (mf->pipe) { pclose(mf->pipe); mf->pipe = nullptr; }
}

bool TerminalVideo::openReader(double startSec) {
    close();
    std::string vf = "fps=" + std::to_string(fps) + ",scale=" + std::to_string(outW) + ":" + std::to_string(outH);
    if (flipVertical) vf += ",vflip";
    if (mf->fadeMs > 0 && startSec <= 0.0) vf += ",fade=in:st=0:d=" + std::to_string(mf->fadeMs / 1000.0);
    std::string cmd = toolCommand("ffmpeg") + " -nostdin -v quiet ";
    if (startSec > 0.0) cmd += "-ss " + std::to_string(startSec) + " ";
    cmd += "-i " + shellQuote(videoPath) +
           " -vf " + shellQuote(vf) + " -f rawvideo -pix_fmt rgba -";
    mf->pipe = popen(cmd.c_str(), "r");
    return mf->pipe != nullptr;
}

bool TerminalVideo::load(const std::string& path, int sizePercent) {
    loaded = false;
    videoPath = expandHome(path);

    std::string probe = toolCommand("ffprobe") + " -v error -select_streams v:0 -show_entries "
                        "stream=width,height,avg_frame_rate -of csv=p=0 " + shellQuote(videoPath) + " 2>/dev/null";
    FILE* p = popen(probe.c_str(), "r");
    if (!p) return false;
    int w = 0, h = 0, num = 0, den = 0;
    int got = fscanf(p, "%d,%d,%d/%d", &w, &h, &num, &den);
    pclose(p);
    if (got < 2 || w <= 0 || h <= 0) return false;
    if (got == 4 && num > 0 && den > 0) fps = std::min(fps, std::max(1, (num + den / 2) / den));

    srcW = w;
    srcH = h;
    sizePct = sizePercent > 0 ? sizePercent : 100;
    framesRead = 0;
    outW = std::max(1, srcW * sizePct / 100);
    outH = std::max(1, srcH * sizePct / 100);
    terminalCellSize(cellWidthPx, cellHeightPx, cellNowW, cellNowH);
    fitToCells(encodeOpts.protocol, cellNowW, cellNowH, outW, outH, colSpan, rowSpan);
    rgba.resize((size_t)outW * outH * 4);
    winsize ws{};   // baseline for zoom detection, measured the same way as the check
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col && ws.ws_row) {
        cellNowW = ws.ws_xpixel / ws.ws_col;
        cellNowH = ws.ws_ypixel / ws.ws_row;
    }
    baseCellH = cellNowH;
    return loaded = openReader();
}

bool TerminalVideo::nextFrame(std::string& out) {
    if (!mf->pipe) return false;
    if (fread(rgba.data(), 1, rgba.size(), mf->pipe) != rgba.size()) return false;
    ++framesRead;
    out.clear();
    return encodePixels(rgba.data(), outW, outH, encodeOpts, out);
}

bool TerminalVideo::restart() {
    framesRead = 0;
    return loaded && openReader();
}

bool TerminalVideo::refitIfZoomed() {
    winsize ws{};
    if (!loaded || ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) != 0) return false;
    if (!ws.ws_col || !ws.ws_row || !ws.ws_xpixel || !ws.ws_ypixel) return false;

    int cw = ws.ws_xpixel / ws.ws_col;
    int ch = ws.ws_ypixel / ws.ws_row;
    if (cw <= 0 || ch <= 0 || (cw == cellNowW && ch == cellNowH)) return false;
    cellNowW = cw;
    cellNowH = ch;

    // one factor for both sides, so the aspect ratio stays the same
    double zoom = baseCellH > 0 ? (double)ch / baseCellH : 1.0;
    outW = std::max(1, (int)(srcW * sizePct / 100.0 * zoom + 0.5));
    outH = std::max(1, (int)(srcH * sizePct / 100.0 * zoom + 0.5));
    fitToCells(encodeOpts.protocol, cw, ch, outW, outH, colSpan, rowSpan);
    rgba.resize((size_t)outW * outH * 4);

    // resume from the frame on screen
    if (framesRead > 0) --framesRead;
    loaded = openReader((double)framesRead / fps);
    return loaded;
}
