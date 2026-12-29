// Unpacks the ffmpeg/ffprobe stored inside the binaryfetch executable into
// the user's own data folder (no root needed). Returns "" if unavailable.
#include <string>

#ifdef BINARYFETCH_EMBEDDED_FFMPEG
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <unistd.h>

extern "C" const char bf_ffmpeg_start[], bf_ffmpeg_end[];
extern "C" const char bf_ffprobe_start[], bf_ffprobe_end[];

std::string bundledTool(const std::string& name) {
    namespace fs = std::filesystem;
    const char* begin = name == "ffmpeg" ? bf_ffmpeg_start : bf_ffprobe_start;
    const char* end   = name == "ffmpeg" ? bf_ffmpeg_end   : bf_ffprobe_end;
    const auto size = static_cast<std::uintmax_t>(end - begin);

    const char* xdg  = std::getenv("XDG_DATA_HOME");
    const char* home = std::getenv("HOME");
    fs::path base;
    if (xdg && *xdg == '/')  base = xdg;
    else if (home && *home)  base = fs::path(home) / ".local/share";
    else return "";

    // The ID changes when the bundled build changes, so updates re-unpack.
    const fs::path dir = base / "binaryfetch" / ("ffmpeg-" BINARYFETCH_FFMPEG_ID);
    const fs::path file = dir / name;

    std::error_code ec;
    if (fs::file_size(file, ec) == size && !ec && access(file.c_str(), X_OK) == 0)
        return file.string();

    fs::create_directories(dir, ec);
    if (ec) return "";

    // Write to a temp file, then rename, so a half-written file is never run.
    const fs::path tmp = dir / (name + ".tmp" + std::to_string(getpid()));
    std::ofstream out(tmp, std::ios::binary);
    out.write(begin, end - begin);
    out.close();
    if (out) fs::permissions(tmp, fs::perms::owner_all, ec);
    if (out && !ec) fs::rename(tmp, file, ec);
    if (!out || ec) { fs::remove(tmp, ec); return ""; }
    return file.string();
}
#else
std::string bundledTool(const std::string&) { return ""; }
#endif
