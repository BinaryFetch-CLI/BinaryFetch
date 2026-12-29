#!/usr/bin/env bash
# Builds a small LGPL-only ffmpeg + ffprobe for bundling.
# Usage: ./Build-Release-Cmd/build-ffmpeg.sh [version]
# Without an argument, reads Build-Release-Cmd/FFMPEG_VERSION
# Needs: curl, tar, xz, make, gcc, nasm (x86)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VER="${1:-$(tr -d '[:space:]' < "$ROOT/Build-Release-Cmd/FFMPEG_VERSION")}"
[ -n "$VER" ] || { echo "Put a version in Build-Release-Cmd/FFMPEG_VERSION"; exit 1; }
CACHE="$ROOT/build-linux/ffmpeg"
WORK="$(mktemp -d)"   # compile inside Linux, safe under WSL
trap 'rm -rf "$WORK"' EXIT
OUT="$ROOT/src/BinaryFetch/dependencies/Linux/ffmpeg"
LIC="$ROOT/Icon & License/THIRD_PARTY_LICENSES/FFmpeg"
TARBALL="ffmpeg-$VER.tar.xz"

mkdir -p "$CACHE" "$OUT" "$LIC/LICENSES"
cd "$CACHE"
[ -f "$TARBALL" ] || curl -fL -o "$TARBALL" "https://ffmpeg.org/releases/$TARBALL"
tar -xf "$TARBALL" -C "$WORK"
cd "$WORK/ffmpeg-$VER"

# No --enable-gpl / --enable-nonfree, so the result stays LGPL.
FLAGS=(--disable-everything --disable-autodetect --enable-pthreads --enable-small
       --disable-doc --disable-debug --disable-network --disable-devices --disable-ffplay
       --enable-protocol=file,pipe
       --enable-demuxer=mov,matroska,gif,avi
       --enable-decoder=h264,hevc,vp8,vp9,mpeg4,mjpeg,gif
       --enable-parser=h264,hevc,vp8,vp9,mpeg4video,mjpeg
       --enable-encoder=rawvideo --enable-muxer=rawvideo
       --enable-filter=scale,fps,format,crop,pad,transpose,hflip,vflip,fade)
./configure "${FLAGS[@]}"
make -j"$(nproc)"

strip ffmpeg ffprobe
cp ffmpeg ffprobe "$OUT/"
cp COPYING.LGPLv2.1 LICENSE.md "$LIC/LICENSES/"
cat > "$LIC/NOTICE.txt" <<NOTE
BinaryFetch includes unmodified ffmpeg and ffprobe programs from FFmpeg $VER
(https://ffmpeg.org), licensed under the GNU LGPL v2.1 or later.
They are separate programs and are not covered by BinaryFetch's MPL-2.0.
Copyright (c) the FFmpeg developers. See LICENSES/.

Source: $TARBALL, published with each BinaryFetch release.
Build:  ./configure ${FLAGS[*]} && make
NOTE
echo "Done. Upload this with your release: $CACHE/$TARBALL"
