// Video.h
// Windows-only. Decodes via Windows Media Foundation (built into Windows,
// no external dependency) and Sixel-encodes one frame at a time.
#pragma once
#include <string>
#include <vector>
#include "PixelEncoders.h"

class TerminalVideo {
public:
    TerminalVideo();
    ~TerminalVideo();
    TerminalVideo(const TerminalVideo&) = delete;
    TerminalVideo& operator=(const TerminalVideo&) = delete;

    void setPadding(int up, int left, int right);
    int  getPaddingUp() const;
    int  getPaddingLeft() const;
    int  getPaddingRight() const;
    int  getRowSpan() const;
    int  getColSpan() const;
    bool isLoaded() const;

    void setCellHeightPx(int px);
    void setCellWidthPx(int px);
    void setEncodeOptions(const EncodeOptions& o) { encodeOpts = o; }

    void setFps(int fps);          // clamped to 1..60 (and to the video's own fps)
    int  getFps() const;
    void setFlipVertical(bool f);  // use if the video appears upside down
    void setFadeInMs(int ms);      // fade-in from black on launch; 0 = off. Call before load()

    bool load(const std::string& path, int sizePercent);
    bool nextFrame(std::string& outEncoded);   // false at end of video
    bool restart();                            // back to the start (looping)
    bool refitIfZoomed();                      // Linux only
    void close();

private:
    struct MFState;
    bool openReader(double startSec = 0.0);
#ifndef _WIN32
    int srcW = 0, srcH = 0, sizePct = 100;
    int cellNowW = 0, cellNowH = 0;
    int baseCellH = 0;              // cell height at launch
    long long framesRead = 0;
#endif

    int rowSpan, colSpan;
    int paddingUp, paddingLeft, paddingRight;
    int cellHeightPx, cellWidthPx;
    int fps;
    int outW, outH;
    bool loaded;
    bool flipVertical;
    std::string videoPath;
    std::vector<unsigned char> rgba;
    MFState* mf;
    EncodeOptions encodeOpts;
};