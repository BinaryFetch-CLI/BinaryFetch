// Video.cpp — Linux implementation. Decodes through the ffmpeg command
// (runtime dependency only: sudo apt install ffmpeg).
#include "core/Video.h"
#include "core/posix_console.h"
#include <cstdio>
#include <algorithm>

struct TerminalVideo::MFState {   // name comes from the shared header
    FILE* pipe = nullptr;
    int fadeMs = 0;
};

static std::string shellQuote(const std::string& s) {
    std::string q = "'";
    for (char c : s) { if (c == '\'') q += "'\\''"; else q += c; }
    return q + "'";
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

bool TerminalVideo::openReader() {
    close();
    std::string vf = "fps=" + std::to_string(fps) + ",scale=" + std::to_string(outW) + ":" + std::to_string(outH);
    if (flipVertical) vf += ",vflip";
    if (mf->fadeMs > 0) vf += ",fade=in:st=0:d=" + std::to_string(mf->fadeMs / 1000.0);
    std::string cmd = "ffmpeg -nostdin -v quiet -i " + shellQuote(videoPath) +
                      " -vf " + shellQuote(vf) + " -f rawvideo -pix_fmt rgba -";
    mf->pipe = popen(cmd.c_str(), "r");
    return mf->pipe != nullptr;
}

bool TerminalVideo::load(const std::string& path, int sizePercent) {
    loaded = false;
    videoPath = expandHome(path);

    std::string probe = "ffprobe -v error -select_streams v:0 -show_entries "
                        "stream=width,height,avg_frame_rate -of csv=p=0 " + shellQuote(videoPath) + " 2>/dev/null";
    FILE* p = popen(probe.c_str(), "r");
    if (!p) return false;
    int w = 0, h = 0, num = 0, den = 0;
    int got = fscanf(p, "%d,%d,%d/%d", &w, &h, &num, &den);
    pclose(p);
    if (got < 2 || w <= 0 || h <= 0) return false;
    if (got == 4 && num > 0 && den > 0) fps = std::min(fps, std::max(1, (num + den / 2) / den));

    int pct = sizePercent > 0 ? sizePercent : 100;
    outW = std::max(1, w * pct / 100);
    outH = std::max(1, h * pct / 100);
    int cellW, cellH;
    terminalCellSize(cellWidthPx, cellHeightPx, cellW, cellH);
    fitToCells(encodeOpts.protocol, cellW, cellH, outW, outH, colSpan, rowSpan);
    rgba.resize((size_t)outW * outH * 4);
    return loaded = openReader();
}

bool TerminalVideo::nextFrame(std::string& out) {
    if (!mf->pipe) return false;
    if (fread(rgba.data(), 1, rgba.size(), mf->pipe) != rgba.size()) return false;
    out.clear();
    return encodePixels(rgba.data(), outW, outH, encodeOpts, out);
}

bool TerminalVideo::restart() { return loaded && openReader(); }
