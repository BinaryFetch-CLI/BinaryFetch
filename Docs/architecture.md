# BinaryFetch Architecture

BinaryFetch is a C++17 system information CLI for Windows and Linux. CMake builds one target, `BinaryFetch`, from shared sources plus one OS-specific source folder. The full diagram is in [`BinaryFetch.drawio`](BinaryFetch.drawio).

> Written against the `Linux-Dev` branch (commit `9bcf7b6`, 27 December 2026). `main` differs: it has no Linux `Gif.cpp` or `Video.cpp`, and no `cpp/neutral/`. Runtime behaviour was read from the code. Roles of individual info modules are mostly inferred from their names.

## 1. Layers

| Layer | Location (under `src/BinaryFetch/`) | Contents |
|---|---|---|
| Entry point | `cpp/main.cpp` | Shared by both systems |
| Neutral | `cpp/neutral/`, `include/` | Pixel encoder and headers |
| Windows | `cpp/windows/` | 31 `.cpp` files |
| Linux | `cpp/Linux/` | 32 `.cpp` files |
| Dependencies | `dependencies/` | nlohmann json, stb_image, NVAPI, NVML |
| Resources | `resources/` | Default config, Windows resources |

## 2. What happens when you run `binaryfetch`

1. **Config loads.** `main()` creates `ConfigManager config(CONFIG_MODE)`.
2. **Art is chosen.** Video, then GIF, then Image, then ASCII. Only the highest enabled type that loads successfully is used.
3. **Output mode is chosen.** Video, or an animated GIF with `viewer_mode`, uses *viewer mode*. Everything else uses `LivePrinter`.
4. **Module objects are created** (`OSInfo`, `CPUInfo`, `CompactGPU`, `DiskInfo`, `TimeInfo` and so on).
5. **Sections are registered** in `main.cpp` as `sections["name"] = [&]() { ... };`.
6. **Sections run** in the order given by `section_order`.
7. **Art is finished.** `lp.finish()` prints any art rows left over, then a GIF animates if it can.

```mermaid
flowchart TD
    S([Start]) --> C[ConfigManager loads config]
    C --> A{Pick art: Video > GIF > Image > ASCII}
    A --> M{Viewer mode?}
    M -- yes --> CAP[Capture info text into a buffer] --> R[Run sections] --> V[runVideoViewer / runGifViewer]
    M -- no --> LP[LivePrinter] --> R2[Run sections, one line beside art] --> F[finish, then GIF loop if animated]
```

## 3. Configuration (`config_management.cpp`)

### Where the config comes from

`CONFIG_MODE` is a constant in `main.cpp`.

| Mode | Reads | Use |
|---|---|---|
| `Production` | User folder. Writes the embedded default if none exists | Releases. **Set this before shipping** |
| `ReleaseSource` | `resources/Default_JSON_theme_windows_RC/` | Editing the shipping default. Rebuild to embed it |
| `Dev` | `resources/Dev_jsonc/` | Development |

In `Production`, `.jsonc` wins over `.json`. An existing file is never overwritten. On Windows the default is embedded resource `101`.

| OS | Folder |
|---|---|
| Windows | `C:\Users\Public\BinaryFetch\` |
| Linux | `$XDG_CONFIG_HOME/binaryfetch/` or `~/.config/binaryfetch/` |

### How modules read it

- `isEnabled(section)` turns a whole section on or off.
- `getNestedBool`, `getNestedInt` and `getNestedString` read settings by path, such as `art` and `Gif.loop`.
- `getColor`, `getLabel` and `getPrefix` supply the look of each line.
- `getLayoutOrder()` returns `section_order`, with a built-in default.
- `runOrderedFields()` orders fields inside a line. A blank entry such as `" "` prints as a spacer. Unknown names warn in debug builds.

## 4. Sections

Each name below can appear in `section_order`.

- **Header:** `header_settings`
- **Compact:** `compact_date_and_time`, `compact_operating_system`, `compact_processor`, `compact_graphics_card`, `compact_display_monitor`, `compact_system_memory`, `compact_audio_devices`, `compact_resource_usage`, `compact_user_account`, `compact_network_connection`, `compact_disk_storage`
- **Detailed:** `detailed_system_memory`, `detailed_disk_storage`, `detailed_network_connection`, `detailed_operating_system`, `detailed_processor`, `detailed_graphics_card`, `detailed_display_monitor`, `detailed_bios_and_motherboard`, `detailed_user_account`, `detailed_resource_usage`, `detailed_audio_and_power`
- **Other:** `dummy_network_info`

Modules collect data. The section code in `main.cpp` formats it.

## 5. Printing beside the art (`LivePrinter`)

`LivePrinter` lives in `main.cpp` and prints info one line at a time.

- **ASCII:** prints one art row, pads it, then the info text.
- **Image:** leaves a blank gap of the image's width. It then saves the cursor, jumps up, draws the image and restores the cursor. Saved positions are used because terminals can lose track of the cursor after Sixel data.
- **GIF:** draws frame 0 as a placeholder, then animates only if the block is still on screen.
- **Viewer mode:** info is captured first, and the viewer lays out both the frames and the text.

## 6. Rendering pipeline

| Class | Windows | Linux |
|---|---|---|
| `TerminalImage` | `stb_image` | `stb_image` |
| `TerminalGif` | `stb_image` | `stb_image` |
| `TerminalVideo` | Media Foundation | `ffprobe` and `ffmpeg` through `popen` |

All of them produce RGBA pixels and call `encodePixels()`.

| Protocol | Notes |
|---|---|
| Sixel (default) | `Legacy`: 6x6x6 cube plus gray ramp. `Dithered`: 6x7x6 cube with 8x8 Bayer dithering |
| HalfBlock | Coloured text characters |
| Kitty | Kitty graphics protocol |
| iTerm2 | Inline images |

Pixels with alpha below 128 are transparent by default. `TerminalImage` crops to the visible area, so padding is measured from the picture itself. `PixelEncoders` uses no platform headers, which is why both systems can share it.

> **Linux video needs FFmpeg installed.** The README currently says no extra software is required, which is only true for Windows.

## 7. ASCII art (`AsciiArt.cpp`)

It loads `BinaryArt.txt`, creating it from built-in art if missing. It applies `$1` to `$15` colour codes and measures visible width, ignoring ANSI codes, so columns line up. Linux also has `linux_ascii_database.cpp` with distro art.

## 8. Platform data sources

| | Windows | Linux |
|---|---|---|
| General | Win32 and WMI | `/proc`, `/sys`, `/etc`, and shell commands via `popen` |
| NVIDIA | NVAPI: `GPUInfo`, `DtailedGPUInfo`, `PerformanceInfo`, `CompactGPU`, `CompactPerformance` | NVML / NVIDIA data: `DtailedGPUInfo`, `PerformanceInfo`, `CompactGPU` |

## 9. Adding a new section

1. Put data collection in a module under both `cpp/windows/` and `cpp/Linux/`, with one shared header in `include/`.
2. Add the module name to `COMPACT` or `DETAILED` in `CMakeLists.txt`.
3. Register `sections["my_section"]` in `main.cpp`.
4. Add `my_section` settings and its `section_order` entry to the default config.
5. Add it to the default list in `getLayoutOrder()` on both systems.

## 10. Build flow

```mermaid
flowchart LR
    CM[CMakeLists.txt] --> S[main.cpp + PixelEncoders.cpp]
    S --> W[cpp/windows + .rc files + NVAPI]
    S --> L[cpp/Linux + generated config header]
    W -->|MSVC| WE[BinaryFetch.exe] --> IS[Inno Setup installer]
    L -->|Clang| LB[BinaryFetch]
```

| | Windows | Linux |
|---|---|---|
| Default config | Embedded through resource files | `embedded_config.h.in` generates `embedded_default_config.h` |
| NVIDIA | NVAPI, required to configure | NVML, only if `nvml.h` exists |
| Libraries | user32, shell32, advapi32, psapi, iphlpapi, wbemuuid, ole32, oleaut32, version | Threads, dl |
| Flags | `/utf-8 /W4 /permissive-`, static runtime | `-Wall -Wextra -Wpedantic` |

CMake does not force a compiler. MSVC and Clang are the ones shown in the project's workflow diagram.

## 11. Source files

Windows and Linux use the same module names in separate folders.

### compact/ (12)

| File | Role |
|---|---|
| `compact_disk_info.cpp` | Disk letters and usage |
| `CompactAudio.cpp` | Audio input/output |
| `CompactCPU.cpp` | CPU name, cores, threads, clock |
| `CompactGPU.cpp` | GPU name, usage, VRAM |
| `CompactMemory.cpp` | RAM total, free, used |
| `CompactNetwork.cpp` | Network name, type, IP |
| `CompactOS.cpp` | OS name, build, uptime |
| `CompactPerformance.cpp` | CPU/GPU/RAM/disk load |
| `CompactScreen.cpp` | Monitors, resolution, refresh |
| `CompactSystem.cpp` | BIOS / motherboard summary |
| `CompactUser.cpp` | Username, domain, type |
| `TimeInfo.cpp` | Date and time |

### core/ (5 on Windows, 6 on Linux)

| File | Role |
|---|---|
| `AsciiArt.cpp` | ASCII art loading and printing beside info |
| `config_management.cpp` | Loads config; colors, ordering, emoji |
| `Gif.cpp` | Live GIF playback |
| `Image.cpp` | Static image rendering |
| `Video.cpp` | Video decoding and playback |
| `linux_ascii_database.cpp` | Built-in distro ASCII art |

`linux_ascii_database.cpp` is Linux only.

### detailed/ (14)

| File | Role |
|---|---|
| `CPUInfo.cpp` | CPU details and caches |
| `DisplayInfo.cpp` | Detailed display data |
| `DtailedGPUInfo.cpp` | Extended GPU data |
| `ExtraInfo.cpp` | Audio and power devices |
| `GPUInfo.cpp` | GPU basics |
| `Helpers.cpp` | Shared helper functions |
| `MemoryInfo.cpp` | RAM modules |
| `NetworkInfo.cpp` | IP, MAC, speeds |
| `OSInfo.cpp` | Kernel, install date |
| `PerformanceInfo.cpp` | Uptime and load |
| `personalization_info.cpp` | Personalization details |
| `StorageInfo.cpp` | Drives and speeds |
| `SystemInfo.cpp` | BIOS and motherboard |
| `UserInfo.cpp` | User and computer name |

### neutral/

| File | Role |
|---|---|
| `PixelEncoders.cpp` | Shared pixel encoder for Image, Gif and Video |

## 12. Headers (`include/`)

- **compact/:** `compact_disk_info.h`, `CompactAudio.h`, `CompactCPU.h`, `CompactGPU.h`, `CompactMemory.h`, `CompactNetwork.h`, `CompactOS.h`, `CompactPerformance.h`, `CompactScreen.h`, `CompactSystem.h`, `CompactUser.h`, `TimeInfo.h`
- **core/:** `AsciiArt.h`, `config_management.h`, `Gif.h`, `Image.h`, `json.hpp`, `linux_ascii_database.h`, `PixelEncoders.h`, `posix_console.h`, `resource.h`, `Video.h`
- **detailed/:** `CPUInfo.h`, `DetailedGPUInfo.h`, `DisplayInfo.h`, `ExtraInfo.h`, `GPUInfo.h`, `MemoryInfo.h`, `NetworkInfo.h`, `OSInfo.h`, `PerformanceInfo.h`, `StorageInfo.h`, `SystemInfo.h`, `UserInfo.h`

## 13. Everything else

### Dependencies

```text
nlohmann/json.hpp
Windows/NVAPI/nvapi-main/
  nvapi.h + headers
  amd64/nvapi64.lib (linked)
  x86/nvapi.lib, docs, samples
Windows/stb_image/
  stb_image.h
  stb_image_write.h
Linux/NVML/usr/include/nvml.h
```

### Resources + CMake

```text
resources/binary_fetch_v1.rc
resources/resources.rc
resources/version_info.rc
Default_JSON_theme_windows_RC/
  Default_BinaryFetch_Config.jsonc
Dev_jsonc/
  Dev_BinaryFetch_Config.jsonc
CMake/embedded_config.h.in
CMake/Default.cmake
CMake/DefaultCXX.cmake
CMake/DefaultFortran.cmake
CMake/Utils.cmake
```

### Build + Release

```text
CMakeLists.txt
OLD_CMakeLists.txt
build.cmd / build.sh
build-setup.cmd
release.cmd / release.sh
releaselinux.cmd
build.md
installer/BinaryFetch.iss
.github/workflows/release.yaml
Icon & License/BinaryFetch.ico
Icon & License/license.txt
```

### Docs + Themes + Tools

```text
README.md, CONTRIBUTING.md
CODE_OF_CONDUCT.md, LICENSE
Docs/BinaryFetch.drawio
src docs/Json_rules.md
Terminal_Config/ (2 files)
Json_themes_for_devs/
  00 to 08 .json themes
  09_cyberpunk
Ascii_DataBase_Generator.py/
  ascii_art_database_generator.py
cpp/Linux_test_main.cpp, main.txt
include/Garbage/ (legacy notes)
```

Not listed: `.git/`, `build/`, `build-linux/`, `build-logs/`, release packages and `.drawio-chrome/`. NVAPI's own headers and samples are summarised.

## 14. Known inconsistencies

- `DtailedGPUInfo.cpp` is spelled differently from `DetailedGPUInfo.h`.
- `Helpers` and `personalization_info` have no matching header in `include/detailed/`.
- Linux builds add `dependencies/Windows/stb_image` to their include path.
- `Helpers.cpp` and `personalization_info.cpp` are empty on both systems.
- CMake declares version 1.0.0, while the README refers to v1.8.
