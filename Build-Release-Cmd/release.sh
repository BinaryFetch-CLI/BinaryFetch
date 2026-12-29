#!/usr/bin/env bash
# Builds, packages and publishes a BinaryFetch release from Linux.
# Usage: ./Build-Release-Cmd/release.sh [version] [normal|ffmpeg|both]
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")/.."
SRC="$PWD"
OUT="$SRC/Build-Setup-Linux"
die()  { echo "Error: $*" >&2; exit 1; }
have() { command -v "$1" >/dev/null 2>&1; }

# ---------- 1. Checks ----------
for t in git gh cmake tar sha256sum curl xz make gcc; do have "$t" || die "$t is not installed"; done
gh auth status >/dev/null 2>&1 || die "Sign in first: gh auth login"
git diff --quiet HEAD || die "Commit and push your changes first."
git fetch -q
[ -n "$(git branch -r --contains HEAD)" ] || die "Push your commits first."
grep -qE 'CONFIG_MODE *= *ConfigMode::Production' src/BinaryFetch/cpp/main.cpp \
    || die "Set CONFIG_MODE to Production in main.cpp first."
LICENSE="$SRC/Icon & License/license.txt"
[ -f "$LICENSE" ] || die "Missing: $LICENSE"

# ---------- 2. Version ----------
VER="${1:-}"
[ -n "$VER" ] || read -rp "Version (example 1.0.0): " VER
VER="${VER#[vV]}"
[[ "$VER" =~ ^[0-9]+(\.[0-9]+)*$ ]] || die "Use numbers and dots only, e.g. 1.0.0"

VARIANT="${2:-}"
if [ -z "$VARIANT" ]; then
    echo "Which Linux builds?  1) normal only  2) ffmpeg only  3) both"
    read -rp "Choice [1-3]: " c
    case "$c" in 1) VARIANT=normal ;; 2) VARIANT=ffmpeg ;; 3) VARIANT=both ;; *) die "Pick 1, 2 or 3" ;; esac
fi
VARIANT="${VARIANT,,}"
[[ "$VARIANT" =~ ^(normal|ffmpeg|both)$ ]] || die "Build type must be normal, ffmpeg or both"

# ---------- 3. Media for the release notes (optional) ----------
MEDIA=()
echo
echo "Add images, GIFs or videos to the release notes."
echo "Type a file path (Tab completes), or press Enter to skip/finish."
while read -erp "Media path: " p && [ -n "$p" ]; do
    p="${p%"${p##*[![:space:]]}"}"                  # trailing spaces
    p="${p#[\'\"]}"; p="${p%[\'\"]}"                # quotes from drag and drop
    p="${p/#\~/$HOME}"
    [ -f "$p" ] || { echo "  Not found: $p"; continue; }
    ext="${p##*.}"
    case "${ext,,}" in
        png|jpg|jpeg|webp) echo "  Added image"; MEDIA+=("image:$p") ;;
        gif)               echo "  Added GIF";   MEDIA+=("gif:$p") ;;
        mp4|mkv|webm|mov)  echo "  Added video"; MEDIA+=("video:$p") ;;
        *)                 echo "  Unsupported type: .$ext" ;;
    esac
done

# ---------- 4. Build and package ----------
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
WORK="$TMP/work"
rm -rf "$OUT"; mkdir -p "$OUT" "$TMP/media" "$WORK"
HELPER="$SRC/Build-Release-Cmd/linux-release.sh"
bash "$HELPER" build "$VER" "$VARIANT" "$OUT"

# ---------- 5. What is already on this release ----------
EXISTS=0
if gh release view "v$VER" >/dev/null 2>&1; then
    EXISTS=1
    gh release view "v$VER" --json assets -q '.assets[].name' > "$WORK/existing.txt"
    gh release view "v$VER" --json body -q .body > "$WORK/old.md"
    gh release download "v$VER" -p SHA256SUMS-linux.txt -O "$WORK/old-sums.txt" >/dev/null 2>&1 || true
fi
bash "$HELPER" sums "$OUT" SHA256SUMS-linux.txt "$WORK"

# ---------- 6. Windows files: only if Windows is reachable (WSL) ----------
WIN=()
if have cmd.exe && [[ "$SRC" == /mnt/* ]]; then
    echo "=== Windows ==="
    if cmd.exe /c "Build-Release-Cmd\\build-setup.cmd $VER" </dev/null; then
        for f in "$SRC"/Build-Setup/*"$VER"*; do [ -f "$f" ] && WIN+=("$f"); done
    else
        echo "Windows build failed, skipping it."
    fi
else
    echo "Windows not found, skipping."
fi

# ---------- 7. Release notes ----------
REPO_URL="$(gh repo view --json url -q .url)"
[ -n "$REPO_URL" ] || die "Could not read the repository address."
URL="$REPO_URL/releases/download/v$VER"
NOTES="$TMP/release-notes.md"
# Copies media under safe names (GitHub renames files with spaces) and prints markdown
media_notes() {
    local i=0 item type path ext name
    [ "${#MEDIA[@]}" -gt 0 ] || return 0
    printf '## Preview\n\n'
    for item in "${MEDIA[@]}"; do
        type="${item%%:*}"; path="${item#*:}"; i=$((i + 1))
        ext="${path##*.}"; name="preview-$i.${ext,,}"
        cp "$path" "$TMP/media/$name"
        if [ "$type" = video ]; then
            # Release files can't play inline, so show a short GIF of the video
            if have ffmpeg && ffmpeg -nostdin -v error -y -t 8 -i "$path" \
                    -vf "fps=12,scale=720:-1:flags=lanczos" "$TMP/media/preview-$i-clip.gif" </dev/null; then
                printf '![Video preview %s](%s/preview-%s-clip.gif)\n\n' "$i" "$URL" "$i"
            fi
            printf '[Download the full video](%s/%s)\n\n' "$URL" "$name"
        else
            printf '![Preview %s](%s/%s)\n\n' "$i" "$URL" "$name"
        fi
    done
}

if [ "${#MEDIA[@]}" -gt 0 ]; then
    { echo '<!-- preview:start -->'; media_notes; echo '<!-- preview:end -->'; } > "$WORK/preview.md"
fi
# Windows files from this run are listed in the notes too
for f in ${WIN[@]+"${WIN[@]}"}; do echo "${f##*/}" >> "$WORK/existing.txt"; done
bash "$HELPER" notes "$VER" "$REPO_URL" "$OUT" "$WORK" "$NOTES"

# ---------- 8. Publish ----------
FILES=("$OUT"/*)
for f in ${WIN[@]+"${WIN[@]}"} "$TMP"/media/*; do [ -f "$f" ] && FILES+=("$f"); done

echo
echo "Files for v$VER:"
printf '  %s\n' "${FILES[@]##*/}"
echo
echo "================ RELEASE NOTES ================"
cat "$NOTES"
echo "==============================================="
read -rp "Publish now? [y/N] " ok
[[ "$ok" =~ ^[Yy]$ ]] || { echo "Cancelled. Packages are in $OUT"; exit 0; }

if [ "$EXISTS" = 1 ]; then
    gh release upload "v$VER" "${FILES[@]}" --clobber
    gh release edit "v$VER" --notes-file "$NOTES"
else
    gh release create "v$VER" "${FILES[@]}" --target "$(git rev-parse HEAD)" \
        --title "BinaryFetch $VER" --notes-file "$NOTES" --generate-notes
fi
echo "Released v$VER"