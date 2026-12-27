// Gif.cpp — Linux implementation (stb_image is compiled in Image.cpp)
#include "core/Gif.h"
#include "core/posix_console.h"
#include "stb_image.h"
#include <fstream>
#include <iostream>
#include <iterator>

TerminalGif::TerminalGif()
    : rowSpan(0), colSpan(0), paddingUp(0), paddingLeft(0), paddingRight(0),
      cellHeightPx(0), cellWidthPx(0), loaded(false) {}

bool TerminalGif::load(const std::string& path, int sizePercent) {
    loaded = false;
    frameEncoded.clear();
    frameDelaysMs.clear();

    std::ifstream f(expandHome(path), std::ios::binary);
    if (!f) return false;
    std::vector<unsigned char> file((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (file.empty()) return false;

    int w = 0, h = 0, frames = 0, comp = 0;
    int* delays = nullptr;
    unsigned char* px = stbi_load_gif_from_memory(file.data(), (int)file.size(), &delays,
                                                  &w, &h, &frames, &comp, 4);
    if (!px) return false;

    int pct = sizePercent > 0 ? sizePercent : 100;
    int nw = std::max(1, w * pct / 100), nh = std::max(1, h * pct / 100);
    int cellW, cellH;
    terminalCellSize(cellWidthPx, cellHeightPx, cellW, cellH);
    fitToCells(encodeOpts.protocol, cellW, cellH, nw, nh, colSpan, rowSpan);
    bool ok = frames > 0;
    for (int i = 0; ok && i < frames; ++i) {
        std::vector<unsigned char> out = scaleRgba(px + (size_t)i * w * h * 4, w, h, nw, nh);
        std::string enc;
        ok = encodePixels(out.data(), nw, nh, encodeOpts, enc);
        frameEncoded.push_back(std::move(enc));
        frameDelaysMs.push_back(delays && delays[i] > 0 ? delays[i] : 100);
    }
    stbi_image_free(px);
    if (delays) stbi_image_free(delays);
    if (!ok) return false;

    return loaded = true;
}

void TerminalGif::drawFrame(size_t i) const { if (i < frameEncoded.size()) std::cout << frameEncoded[i]; }
bool TerminalGif::isLoaded() const { return loaded; }
size_t TerminalGif::getFrameCount() const { return frameEncoded.size(); }
int TerminalGif::getFrameDelayMs(size_t i) const { return i < frameDelaysMs.size() ? frameDelaysMs[i] : 100; }
int TerminalGif::getRowSpan() const { return rowSpan; }
int TerminalGif::getColSpan() const { return colSpan; }
void TerminalGif::setPadding(int up, int left, int right) { paddingUp = up; paddingLeft = left; paddingRight = right; }
int TerminalGif::getPaddingUp() const { return paddingUp; }
int TerminalGif::getPaddingLeft() const { return paddingLeft; }
int TerminalGif::getPaddingRight() const { return paddingRight; }
void TerminalGif::setCellHeightPx(int px) { cellHeightPx = px; }
int TerminalGif::getCellHeightPx() const { return cellHeightPx; }
void TerminalGif::setCellWidthPx(int px) { cellWidthPx = px; }
int TerminalGif::getCellWidthPx() const { return cellWidthPx; }
