@echo off
setlocal
cd /d "%~dp0.."
set "VER=%~1"
if not defined VER set /p "VER=Version (example 1.0.0): "
if not defined VER goto :fail
if /i "%VER:~0,1%"=="v" set "VER=%VER:~1%"

where gh >nul 2>nul || (echo Install GitHub CLI: winget install GitHub.cli& goto :fail)
gh auth status >nul 2>nul || (echo Sign in first: gh auth login& goto :fail)
git diff --quiet HEAD || (echo Commit and push your changes first.& goto :fail)
git fetch -q
git branch -r --contains HEAD | findstr . >nul || (echo Push your commits first.& goto :fail)

if exist Build-Setup-Linux rmdir /s /q Build-Setup-Linux
set "RUN=tr -d '\r' < Build-Release-Cmd/releaselinux.cmd | sed '1,/^#BASH$/d' | bash -s -- %VER%"

rem Arch is optional and goes first, so the Ubuntu .tar.gz is kept
wsl -d archlinux true >nul 2>nul
if errorlevel 1 goto :ubuntu
wsl -d archlinux -u builder bash -c "%RUN%"
if errorlevel 1 goto :fail

:ubuntu
wsl -d Ubuntu-22.04 bash -c "%RUN%"
if errorlevel 1 goto :fail
wsl -d Ubuntu-22.04 bash -c "cd Build-Setup-Linux && sha256sum *.tar.gz *.deb $(ls *.zst *.rpm 2>/dev/null) > SHA256SUMS-linux.txt"
if errorlevel 1 goto :fail

gh release view v%VER% >nul 2>nul
if errorlevel 1 goto :create
gh release upload v%VER% Build-Setup-Linux/* --clobber
if errorlevel 1 goto :fail
goto :done

:create
for /f %%h in ('git rev-parse HEAD') do set "SHA=%%h"
gh release create v%VER% Build-Setup-Linux/* --target %SHA% --title "BinaryFetch %VER%" --notes-file release-notes.md --generate-notes
if errorlevel 1 goto :fail

:done
if exist release-notes.md del release-notes.md
echo.
echo Released v%VER%. Edit the notes on GitHub.
pause
exit /b 0

:fail
echo Release failed.
pause
exit /b 1

#BASH
main() {
    set -euo pipefail
    VER="$1"
    [[ "$VER" =~ ^[0-9]+(\.[0-9]+)*$ ]] || { echo "Use numbers and dots only, e.g. 1.0.0"; exit 1; }
    command -v cmake >/dev/null || { echo "Install cmake and a compiler in this distro first."; exit 1; }

    SRC="$PWD"
    OUT="$SRC/Build-Setup-Linux"
    TMP="$(mktemp -d)"          # build inside Linux: avoids Windows drive permission errors
    trap 'rm -rf "$TMP"' EXIT
    mkdir -p "$OUT"

    cmake -S "$SRC" -B "$TMP/build" -DCMAKE_BUILD_TYPE=Release
    cmake --build "$TMP/build" --parallel "$(nproc)"
    cp "$TMP/build/bin/Release/BinaryFetch" "$TMP/binaryfetch"
    cp "$SRC/Icon & License/license.txt" "$TMP/license.txt"
    CPU="$(uname -m)"

    tar -czf "$OUT/BinaryFetch-$VER-linux-$CPU.tar.gz" -C "$TMP" binaryfetch license.txt

    if command -v dpkg-deb >/dev/null; then
        DEB="$(dpkg --print-architecture)"
        install -Dm755 "$TMP/binaryfetch" "$TMP/deb/usr/bin/binaryfetch"
        install -Dm644 "$TMP/license.txt" "$TMP/deb/usr/share/doc/binaryfetch/copyright"
        mkdir -p "$TMP/deb/DEBIAN"
        printf '%s\n' "Package: binaryfetch" "Version: $VER" "Architecture: $DEB" \
            "Maintainer: BinaryFetch maintainers" "Depends: libc6, libstdc++6" \
            "Description: System information and hardware monitoring tool" > "$TMP/deb/DEBIAN/control"
        dpkg-deb --root-owner-group --build "$TMP/deb" "$OUT/binaryfetch_${VER}_$DEB.deb"
    fi

    if command -v makepkg >/dev/null; then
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
options=('!strip' '!debug')
package() {
    install -Dm755 "\$startdir/binaryfetch" "\$pkgdir/usr/bin/binaryfetch"
    install -Dm644 "\$startdir/license.txt" "\$pkgdir/usr/share/licenses/binaryfetch/license.txt"
}
PKG
        (cd "$TMP/arch" && PKGDEST="$OUT" PKGEXT=.pkg.tar.zst makepkg -f --nodeps)
    fi

    # Fedora, openSUSE (needs: sudo apt install rpm)
    if command -v rpmbuild >/dev/null; then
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
        echo "Skipped .rpm: run 'sudo apt install rpm' in Ubuntu"
    fi

    # Install commands shown on the release page (GitHub adds a copy button)
    URL="https://github.com/BinaryFetch-CLI/BinaryFetch/releases/download/v$VER"
    block() { printf '### %s\n```bash\n' "$1"; shift; printf '%s\n' "$@"; printf '```\n\n'; }
    {
        printf '## Install on Linux\n\n'
        for f in "$OUT"/*.deb; do [ -f "$f" ] && n="${f##*/}" && block "Ubuntu, Debian, Mint" "wget $URL/$n" "sudo apt install ./$n"; done
        for f in "$OUT"/*.zst; do [ -f "$f" ] && block "Arch, CachyOS, Manjaro" "sudo pacman -U $URL/${f##*/}"; done
        for f in "$OUT"/*.rpm; do [ -f "$f" ] && block "Fedora" "sudo dnf install $URL/${f##*/}"; done
        n="BinaryFetch-$VER-linux-$CPU.tar.gz"
        block "Other distros (portable)" "wget $URL/$n" "tar -xzf $n" "./binaryfetch"
        if [ -f "$SRC/flake.nix" ]; then
            block "NixOS" "nix --extra-experimental-features \"nix-command flakes\" profile install github:BinaryFetch-CLI/BinaryFetch/v$VER"
        fi
        printf 'After installing with a package, run `binaryfetch`.\n'
    } > "$SRC/release-notes.md"
}
main "$@"
