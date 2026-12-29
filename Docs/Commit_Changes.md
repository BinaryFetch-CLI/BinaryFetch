# Linux FFmpeg Bundling and Release Packaging Changes

This document describes the Git working-tree changes inspected on
2026-12-29. It is a change record for the current diff, not a commit message:
no commit was created, and the set of changes may change after this snapshot.
The record includes tracked modifications, new source/license files, and the
generated header currently visible as untracked.

## Summary

The central change is Linux FFmpeg bundling for BinaryFetch video playback:

1. A version-pinned FFmpeg build script compiles reduced `ffmpeg` and `ffprobe`
   programs.
2. CMake can embed both executable files into the Linux BinaryFetch executable.
3. At runtime, BinaryFetch extracts the embedded programs to a per-build
   directory in the user's data directory and uses them for video probing and
   decoding.
4. When a bundled executable is unavailable, the application falls back to
   commands found on `PATH`.
5. Linux release flows now build the pair, publish its source archive, and
   include the relevant third-party license notices in the Linux packages.

The edit also changes Linux release prerequisites and Debian dependency
metadata, adds the FFmpeg license materials, and ignores the local FFmpeg
binary output directory.

## Tracked files changed

### `.gitignore`

- Adds `src/BinaryFetch/dependencies/Linux/ffmpeg/` to the ignore list.
- That directory is the destination for locally built FFmpeg programs, which
  are build products consumed by CMake rather than checked-in source.

### `CMakeLists.txt`

- Adds the non-Windows option `BF_BUNDLE_FFMPEG`, defaulting to `ON`.
- With the option enabled, includes
  `src/BinaryFetch/CMake/BundleFFmpeg.cmake`.
- With the option disabled, adds the bundled-tool stub source so
  `bundledTool()` resolves to an empty path and video code uses system tools
  from `PATH`.
- This branch is gated to non-Windows builds; the Windows build setup is not
  changed by this addition.

### `src/BinaryFetch/cpp/Linux/core/Video.cpp`

- Updates its file-level description to explain bundled FFmpeg with `PATH`
  fallback.
- Adds a command-selection helper that asks `bundledTool()` for the named
  executable. A nonempty path is shell-quoted; an empty path leaves the
  original command name for normal `PATH` lookup.
- Adds `ffmpegAvailable()`, which checks `ffmpeg` and `ffprobe` on `PATH` only
  when the corresponding bundled executable cannot be resolved.
- Uses the selected `ffmpeg` command for raw video decoding and the selected
  `ffprobe` command for reading video stream dimensions and frame rate.
- The existing filters, raw RGBA output, and playback flow are retained.

### `src/BinaryFetch/cpp/main.cpp`

- Declares and calls `ffmpegAvailable()` only outside Windows builds.
- On a failed video load, displays a specific install/download message when
  FFmpeg is unavailable; otherwise, it retains the existing generic fallback
  warning.
- The current diff contains the include line
  `#include "Video.h"#include "Video.h"` in place of the previous single
  `#include "Video.h"`. This is a malformed preprocessor directive and should
  be treated as an apparent build-breaking issue in the current working tree;
  it is documented here, not silently corrected.

### `Build-Release-Cmd/release.cmd`

- The Windows-hosted WSL release routine now installs the Linux tools needed
  for FFmpeg and release packaging: Arch receives `base-devel`, CMake, NASM,
  curl; Ubuntu receives build-essential, CMake, RPM tooling, NASM, curl, and
  xz-utils.
- Before CMake configures BinaryFetch, the embedded Linux build routine invokes
  `build-ffmpeg.sh`, copies the pinned `.tar.xz` source archive to
  `Release-Files`, and stages the third-party license directory.
- Adds the third-party license directory to the portable Linux archive and
  Debian, Arch, and RPM package payloads.
- Debian metadata attempts to infer the minimum `libc6` version from the
  executable's GLIBC symbol versions with `objdump`; if no version is found or
  `objdump` is unavailable, it retains the generic libc/libstdc++ dependency.
- Emits explicit messages when optional `.deb`, Arch, or RPM package tooling is
  unavailable.
- Retains the release upload/create steps and generated install instructions.

**Diff-format note:** this `.cmd` file is stored with CRLF line endings in the
working tree, while its base version is LF. This makes Git show unchanged
lines as removed/re-added and inflates the raw line-change count. The functional
changes above are the changes in addition to that line-ending difference.

### `Build-Release-Cmd/release.sh`

- Extends prerequisite checks to include `curl`, `xz`, `make`, and `gcc`.
- Builds FFmpeg before configuring and building BinaryFetch, copies the
  versioned source archive into the output directory, and stages the notices.
- Includes third-party notices in the portable tarball and Debian, Arch, and
  RPM packages.
- Removes the Arch package's prior optional dependency on a separately
  installed FFmpeg, consistent with the bundled-tool feature.
- Existing release authentication, cleanliness/push checks, package
  generation, checksums, and upload flow otherwise remain in place.

### `Build-Release-Cmd/releaselinux.cmd`

This file is a hybrid Windows batch/WSL launcher followed by a Bash script
separated by the `#BASH` marker.

**Windows/WSL launcher:**

- Continues to accept a version argument or prompt for one, strips an optional
  leading `v`, verifies GitHub CLI authentication and that the current commit
  is clean/pushed, then runs the Linux build in available WSL distributions.
- The checksum command now includes `*.tar.xz` in addition to the Linux
  packages and portable archive, so the FFmpeg source archive is covered by
  `SHA256SUMS-linux.txt`.
- Existing release creation/upload behavior is retained.

**Embedded Bash release routine:**

- Validates the version as dot-separated numerals and requires CMake.
- Builds pinned FFmpeg before BinaryFetch configuration, copies
  `ffmpeg-$FFVER.tar.xz` into `Build-Setup-Linux`, and stages the third-party
  license directory.
- Adds the staged license directory to the portable tarball, Debian package,
  Arch package, and RPM.
- Computes a minimum Debian `libc6` version from GLIBC symbols when possible,
  falling back to `libc6, libstdc++6`.
- Reports when optional package builders are not installed.
- Retains generated Linux install instructions and optional NixOS instructions
  when a `flake.nix` is present.

**Diff-format note:** this `.cmd` file is stored with CRLF line endings in the
working tree, while its base version is LF. This makes Git show unchanged
lines as removed/re-added and inflates the raw line-change count. The functional
changes above are the changes in addition to that line-ending difference.

## New build and runtime files

### `Build-Release-Cmd/FFMPEG_VERSION`

- Contains the pinned version `9.1`.
- The build and release scripts read it to form the FFmpeg source archive name.

### `Build-Release-Cmd/build-ffmpeg.sh`

- Accepts an optional version argument; without one, reads `FFMPEG_VERSION`.
- Downloads `https://ffmpeg.org/releases/ffmpeg-$VER.tar.xz` into the
  `build-linux/ffmpeg` cache if the archive is not already cached.
- Extracts and compiles in a temporary directory, removed when the script
  exits.
- Configures a reduced build: disables autodetection, networking, devices,
  ffplay, docs, and debugging; enables file/pipe protocols; selected MOV,
  Matroska, GIF, and AVI demuxers; selected H.264, HEVC, VP8, VP9, MPEG-4,
  MJPEG, and GIF decoders/parsers; raw-video encoding/muxing; and selected
  scale, frame-rate, format, crop, pad, transpose, flip, and fade filters.
- Does not pass FFmpeg's GPL or nonfree enable switches, as expressed in the
  script's LGPL build intent.
- Strips the resulting executables and copies `ffmpeg` and `ffprobe` to
  `src/BinaryFetch/dependencies/Linux/ffmpeg/`.
- Copies the LGPL license texts and writes a notice under
  `Icon & License/THIRD_PARTY_LICENSES/FFmpeg/`.
- Requires curl, tar, xz, make, gcc, and NASM for x86 builds.

### `src/BinaryFetch/CMake/BundleFFmpeg.cmake`

- Always adds the `bundled_ffmpeg.cpp` implementation to the Linux target.
- Checks whether both local executable files exist.
- If they do, enables assembly and generates a `.S` source that includes the
  executable bytes with `.incbin`, then adds it to the application target.
- Hashes both executables, combines the hashes, and derives a short
  build-specific identifier used by runtime extraction.
- Marks executable files as configure dependencies and object dependencies so
  changes to the embedded tools trigger reconfiguration/rebuild.
- Defines `BINARYFETCH_EMBEDDED_FFMPEG` and `BINARYFETCH_FFMPEG_ID` only when
  both files are present. Otherwise it reports that video will use FFmpeg from
  `PATH`.

### `src/BinaryFetch/cpp/Linux/core/bundled_ffmpeg.cpp`

- Implements `bundledTool(name)`, plus an empty-path implementation for builds
  without embedded binaries.
- Chooses an absolute `XDG_DATA_HOME` when provided; otherwise it uses
  `$HOME/.local/share`. If neither usable base exists, it returns an empty
  path.
- Uses a directory named `binaryfetch/ffmpeg-<build-id>/` to keep distinct
  embedded builds separate and automatically re-extract after embedded tool
  changes.
- Reuses a cached executable only if its size matches the embedded bytes and
  the file has execute permission.
- Otherwise writes the bytes to a PID-specific temporary file, sets
  owner-only permissions, and renames it to the executable name. On extraction
  or filesystem errors it returns an empty path, allowing the caller's
  `PATH` fallback.

## New third-party license and notice files

### `Icon & License/THIRD_PARTY_LICENSES/FFmpeg/LICENSES/COPYING.LGPLv2.1`

- Adds the LGPL v2.1 license text distributed with FFmpeg.

### `Icon & License/THIRD_PARTY_LICENSES/FFmpeg/LICENSES/LICENSE.md`

- Adds FFmpeg's accompanying license information.

### `Icon & License/THIRD_PARTY_LICENSES/FFmpeg/NOTICE.txt`

- Identifies the FFmpeg version and programs, states their LGPL v2.1-or-later
  licensing and separation from BinaryFetch's MPL-2.0, credits FFmpeg
  developers, and points to the license and source archive.
- Generated by `build-ffmpeg.sh` and copied into Linux release packages.

## Generated untracked file

### `build-lite/generated/embedded_default_config.h`

- CMake-generated header containing the default configuration included in the
  Linux build.
- This is generated build output, not a new manually maintained source file.
- It is the only file currently reported under `build-lite` as untracked.

## Files explicitly supplied for review but unchanged

The working-tree status does not show changes to `README.md`,
`Terminal_Config/Terminal_Customization.md`,
`Terminal_Config/Windows_Terminal_Config.json`, `LICENSE`,
`CODE_OF_CONDUCT.md`, `CONTRIBUTING.md`, or `Docs/Json_rules.md`. They are
therefore outside the changed-file descriptions in this record.

## Build and release implications

- For a locally embedded Linux build, run `Build-Release-Cmd/build-ffmpeg.sh`
  before configuring CMake. The release scripts perform this step
  automatically.
- If the embedded executables are absent, or if `BF_BUNDLE_FFMPEG=OFF`, Linux
  video playback relies on `ffmpeg` and `ffprobe` being available on `PATH`.
- FFmpeg source is packaged as a separate `.tar.xz` release asset; third-party
  license materials are included in Linux application packages.
- The feature is Linux-only; this edit does not embed these Linux executables
  into the Windows application.
- The build validation was not run in this session because permission to run
  the build command was denied. The Windows/WSL release paths were not
  exercised here.
