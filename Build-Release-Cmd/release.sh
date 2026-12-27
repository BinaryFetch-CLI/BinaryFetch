#!/usr/bin/env bash
# Builds, packages and publishes a BinaryFetch release from Linux.
# Usage: ./Build-Release-Cmd/release.sh [version]
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")/.."
SRC="$PWD"
OUT="$SRC/Build-Setup-Linux"
die()  { echo "Error: $*" >&2; exit 1; }
have() { command -v "$1" >/dev/null 2>&1; }

# ---------- 1. Checks ----------
for t in git gh cmake tar sha256sum; do have "$t" || die "$t is not installed"; done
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

# ---------- 4. Build ----------
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
rm -rf "$OUT"; mkdir -p "$OUT" "$TMP/media"

cmake -S "$SRC" -B "$TMP/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$TMP/build" --parallel "$(nproc)"
cp "$TMP/build/bin/Release/BinaryFetch" "$TMP/binaryfetch"
cp "$LICENSE" "$TMP/license.txt"
CPU="$(uname -m)"

# ---------- 5. Packages ----------
tar -czf "$OUT/BinaryFetch-$VER-linux-$CPU.tar.gz" -C "$TMP" binaryfetch license.txt

if have dpkg-deb; then
    DEB="$(dpkg --print-architecture)"
    install -Dm755 "$TMP/binaryfetch" "$TMP/deb/usr/bin/binaryfetch"
    install -Dm644 "$TMP/license.txt" "$TMP/deb/usr/share/doc/binaryfetch/copyright"
    mkdir -p "$TMP/deb/DEBIAN"
    DEPS="libc6, libstdc++6"
    if have objdump; then   # record the oldest glibc that can run it
        G="$(objdump -T "$TMP/binaryfetch" | grep -o 'GLIBC_[0-9][0-9.]*' | sed 's/GLIBC_//' | sort -Vu | tail -1)"
        [ -z "$G" ] || DEPS="libc6 (>= $G), libstdc++6"
    fi
    printf '%s\n' "Package: binaryfetch" "Version: $VER" "Architecture: $DEB" \
        "Maintainer: BinaryFetch maintainers" "Depends: $DEPS" \
        "Description: System information and hardware monitoring tool" > "$TMP/deb/DEBIAN/control"
    dpkg-deb --root-owner-group --build "$TMP/deb" "$OUT/binaryfetch_${VER}_$DEB.deb"
else
    echo "Skipped .deb (dpkg-deb not found)"
fi

if have makepkg && [ "$(id -u)" -ne 0 ]; then
    mkdir "$TMP/arch"
    cp "$TMP/binaryfetch" "$TMP/license.txt" "$TMP/arch/"
    cat > "$TMP/arch/PKGBUILD" <<PKG
pkgname=binaryfetch
pkgver=$VER
pkgrel=1
pkgdesc="System information and hardware monitoring tool"
arch=('$CPU')
license=('custom')
depends=('glibc' 'gcc-libs')
optdepends=('ffmpeg: video support')
options=('!strip' '!debug')
package() {
    install -Dm755 "\$startdir/binaryfetch" "\$pkgdir/usr/bin/binaryfetch"
    install -Dm644 "\$startdir/license.txt" "\$pkgdir/usr/share/licenses/binaryfetch/license.txt"
}
PKG
    (cd "$TMP/arch" && PKGDEST="$OUT" PKGEXT=.pkg.tar.zst makepkg -f --nodeps)
else
    echo "Skipped Arch package (needs makepkg and a normal user)"
fi

if have rpmbuild; then
    cat > "$TMP/binaryfetch.spec" <<SPEC
Name: binaryfetch
Version: $VER
Release: 1
Summary: System information and hardware monitoring tool
License: See license.txt
%description
System information and hardware monitoring tool.
%install
install -Dm755 $TMP/binaryfetch %{buildroot}/usr/bin/binaryfetch
%files
/usr/bin/binaryfetch
SPEC
    rpmbuild -bb "$TMP/binaryfetch.spec" --define "_topdir $TMP/rpm" \
        --define "debug_package %{nil}" --define "__strip /bin/true"
    cp "$TMP"/rpm/RPMS/*/*.rpm "$OUT/"
else
    echo "Skipped .rpm (rpmbuild not found)"
fi

(cd "$OUT" && sha256sum -- * > "$TMP/sums" && mv "$TMP/sums" SHA256SUMS-linux.txt)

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
block() { printf '### %s\n```bash\n' "$1"; shift; printf '%s\n' "$@"; printf '```\n\n'; }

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

{
    media_notes
    printf '## Install\n\n'
    for f in ${WIN[@]+"${WIN[@]}"}; do
        [[ "$f" == *.exe ]] && printf '### Windows\nDownload and run `%s`.\n\n' "${f##*/}"
    done
    for f in "$OUT"/*.deb; do [ -f "$f" ] && n="${f##*/}" && block "Ubuntu, Debian, Mint" "wget $URL/$n" "sudo apt install ./$n"; done
    for f in "$OUT"/*.zst; do [ -f "$f" ] && n="${f##*/}" && block "Arch, CachyOS, Manjaro" "curl -LO $URL/$n" "sudo pacman -U ./$n"; done
    for f in "$OUT"/*.rpm; do [ -f "$f" ] && block "Fedora" "sudo dnf install $URL/${f##*/}"; done
    n="BinaryFetch-$VER-linux-$CPU.tar.gz"
    block "Other distros (portable)" "wget $URL/$n" "tar -xzf $n" "./binaryfetch"
    if [ -f "$SRC/flake.nix" ]; then
        block "NixOS" "nix --extra-experimental-features \"nix-command flakes\" profile install github:${REPO_URL#https://github.com/}/v$VER"
    fi
    printf 'After installing with a package, run `binaryfetch`.\n'
} > "$NOTES"

# ---------- 8. Publish ----------
FILES=("$OUT"/*)
for f in ${WIN[@]+"${WIN[@]}"} "$TMP"/media/*; do [ -f "$f" ] && FILES+=("$f"); done

echo
echo "Files for v$VER:"
printf '  %s\n' "${FILES[@]##*/}"
read -rp "Publish now? [y/N] " ok
[[ "$ok" =~ ^[Yy]$ ]] || { echo "Cancelled. Packages are in $OUT"; exit 0; }

if gh release view "v$VER" >/dev/null 2>&1; then
    gh release upload "v$VER" "${FILES[@]}" --clobber
    read -rp "Release exists. Replace its notes? [y/N] " ok
    if [[ "$ok" =~ ^[Yy]$ ]]; then gh release edit "v$VER" --notes-file "$NOTES"; fi
else
    gh release create "v$VER" "${FILES[@]}" --target "$(git rev-parse HEAD)" \
        --title "BinaryFetch $VER" --notes-file "$NOTES" --generate-notes
fi
echo "Released v$VER"
