// Image.cpp — Linux implementation
#include "core/Image.h"
#include "core/posix_console.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <iostream>
#include <cstring>

TerminalImage::TerminalImage()
    : rowSpan(0), colSpan(0), paddingUp(0), paddingLeft(0),
      paddingRight(0), cellHeightPx(0), cellWidthPx(0), loaded(false) {}

bool TerminalImage::load(const std::string& path, int sizePercent) {
    loaded = false;
    int w = 0, h = 0, n = 0;
    unsigned char* px = stbi_load(expandHome(path).c_str(), &w, &h, &n, 4);
    if (!px) return false;

    // Crop to the opaque bounds so transparent margins take no columns
    int minX = w, minY = h, maxX = -1, maxY = -1;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            if (px[((size_t)y * w + x) * 4 + 3] >= encodeOpts.alphaThreshold) {
                minX = std::min(minX, x); maxX = std::max(maxX, x);
                minY = std::min(minY, y); maxY = std::max(maxY, y);
            }
    if (maxX < 0) { stbi_image_free(px); return false; }

    int cw = maxX - minX + 1, ch = maxY - minY + 1;
    std::vector<unsigned char> crop((size_t)cw * ch * 4);
    for (int y = 0; y < ch; ++y)
        std::memcpy(&crop[(size_t)y * cw * 4], px + ((size_t)(y + minY) * w + minX) * 4, (size_t)cw * 4);
    stbi_image_free(px);

    int pct = sizePercent > 0 ? sizePercent : 100;
    int nw = std::max(1, cw * pct / 100), nh = std::max(1, ch * pct / 100);
    int cellW, cellH;
    terminalCellSize(cellWidthPx, cellHeightPx, cellW, cellH);
    int ew = nw, eh = nh;
    fitToCells(encodeOpts.protocol, cellW, cellH, ew, eh, colSpan, rowSpan);
    std::vector<unsigned char> out = scaleRgba(crop.data(), cw, ch, ew, eh);

    encodedData.clear();
    if (!encodePixels(out.data(), ew, eh, encodeOpts, encodedData)) return false;
    return loaded = true;
}

void TerminalImage::draw() const { if (loaded) std::cout << encodedData; }
bool TerminalImage::isLoaded() const { return loaded; }
int TerminalImage::getRowSpan() const { return rowSpan; }
int TerminalImage::getColSpan() const { return colSpan; }
void TerminalImage::setPadding(int up, int left, int right) { paddingUp = up; paddingLeft = left; paddingRight = right; }
int TerminalImage::getPaddingUp() const { return paddingUp; }
int TerminalImage::getPaddingLeft() const { return paddingLeft; }
int TerminalImage::getPaddingRight() const { return paddingRight; }
void TerminalImage::setCellHeightPx(int px) { cellHeightPx = px; }
int TerminalImage::getCellHeightPx() const { return cellHeightPx; }
void TerminalImage::setCellWidthPx(int px) { cellWidthPx = px; }
int TerminalImage::getCellWidthPx() const { return cellWidthPx; }
