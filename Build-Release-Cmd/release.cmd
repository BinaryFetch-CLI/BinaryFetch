@echo off
setlocal
cd /d "%~dp0.."
set "VER=%~1"
if not defined VER set /p "VER=Version (example 1.0.0): "
if not defined VER goto :fail
if /i "%VER:~0,1%"=="v" set "VER=%VER:~1%"

rem WSL distro names. Set these variables yourself if yours differ (see: wsl -l -q)
if not defined ARCH_DISTRO set "ARCH_DISTRO=archlinux"
if not defined UBUNTU_DISTRO set "UBUNTU_DISTRO=Ubuntu-22.04"

where gh >nul 2>nul || (echo Install GitHub CLI: winget install GitHub.cli& goto :fail)
gh auth status >nul 2>nul || (echo Sign in first: gh auth login& goto :fail)
git diff --quiet HEAD || (echo Commit and push your changes first.& goto :fail)
git fetch -q
git branch -r --contains HEAD | findstr . >nul || (echo Push your commits first.& goto :fail)

rem Repository address comes from GitHub, so forks and renames work
set "REPO_URL="
for /f "delims=" %%u in ('gh repo view --json url -q .url') do set "REPO_URL=%%u"
if not defined REPO_URL (echo Could not read the GitHub repository address.& goto :fail)

findstr /r /c:"CONFIG_MODE *= *ConfigMode::Production" src\BinaryFetch\cpp\main.cpp >nul || (echo Set CONFIG_MODE to Production in main.cpp first.& goto :fail)
wsl -d %ARCH_DISTRO% -u root true >nul 2>nul || (echo Arch is missing. Run: wsl --install -d archlinux& goto :fail)
wsl -d %UBUNTU_DISTRO% true >nul 2>nul || (echo Ubuntu is missing. Run: wsl --install -d Ubuntu-22.04& goto :fail)

<nul set /p "=%VER%">Build-Release-Cmd\VERSION
git add Build-Release-Cmd/VERSION || goto :fail
git diff --cached --quiet && goto :nixcheck
git commit -m "Release %VER%" || goto :fail
git push || goto :fail

:nixcheck
echo === NixOS check ===
wsl -d %UBUNTU_DISTRO% bash Build-Release-Cmd/nix-check.sh
if errorlevel 1 goto :fail

echo === Preparing Arch and Ubuntu tools ===
wsl -d %ARCH_DISTRO% -u root bash -c "(command -v makepkg && command -v cmake && command -v g++) >/dev/null || pacman -Syu --noconfirm --needed base-devel cmake; id builder >/dev/null 2>&1 || useradd -m builder"
if errorlevel 1 goto :fail
wsl -d %UBUNTU_DISTRO% -u root bash -c "command -v rpmbuild >/dev/null || (apt-get update && apt-get install -y rpm)"
if errorlevel 1 goto :fail

if exist Release-Files rmdir /s /q Release-Files
mkdir Release-Files || goto :fail
if exist build-logs rmdir /s /q build-logs
mkdir build-logs || goto :fail

echo === Windows ===
powershell -NoProfile -Command "cmd /c 'Build-Release-Cmd\build-setup.cmd %VER% < nul 2>&1' | Tee-Object -FilePath build-logs\windows.log; exit $LASTEXITCODE"
if errorlevel 1 goto :buildfail
copy /y "Build-Setup\*%VER%*" Release-Files\ >nul || goto :buildfail
if not exist "Release-Files\*.exe" (echo Windows installer was not created.& goto :buildfail)

set "RUN=set -o pipefail; tr -d '\r' < Build-Release-Cmd/release.cmd | sed '1,/^#BASH$/d' | bash -s -- %VER% %REPO_URL%"

rem Arch goes first, so the Ubuntu .tar.gz is the one kept
echo === Arch ===
wsl -d %ARCH_DISTRO% -u builder bash -c "%RUN% 2>&1 | tee build-logs/arch.log"
if errorlevel 1 goto :buildfail
if not exist "Release-Files\*.zst" (echo Arch package was not created.& goto :buildfail)

echo === Ubuntu ===
wsl -d %UBUNTU_DISTRO% bash -c "%RUN% 2>&1 | tee build-logs/ubuntu.log"
if errorlevel 1 goto :buildfail
wsl -d %UBUNTU_DISTRO% bash -c "cd Release-Files && rm -f ../sums.tmp && sha256sum * > ../sums.tmp && mv ../sums.tmp SHA256SUMS.txt"
if errorlevel 1 goto :fail

rem ---- What's Changed and contributors, added under the install commands ----
set "SHA="
for /f %%h in ('git rev-parse HEAD') do set "SHA=%%h"
set "PREV="
for /f "delims=" %%t in ('gh release list --exclude-drafts --limit 30 --json tagName -q ".[].tagName"') do if not defined PREV if /i not "%%t"=="v%VER%" set "PREV=%%t"
set "PREVARG="
if defined PREV set "PREVARG=-f previous_tag_name=%PREV%"
gh api repos/{owner}/{repo}/releases/generate-notes -f tag_name=v%VER% -f target_commitish=%SHA% %PREVARG% -q .body > changes.md
if errorlevel 1 goto :fail

rem GitHub lists only pull requests. Without any, list the commits instead.
findstr /c:"What's Changed" changes.md >nul && goto :addnotes
if not defined PREV goto :addnotes
powershell -NoProfile -Command "[Console]::OutputEncoding=[Text.Encoding]::UTF8; $c=(gh api 'repos/{owner}/{repo}/compare/%PREV%...%SHA%' | ConvertFrom-Json).commits; $l=@('## What''s Changed'); foreach($x in $c){$who=if($x.author){'@'+$x.author.login}else{$x.commit.author.name}; $l+='* '+$x.commit.message.Split([char]10)[0]+' by '+$who+' in '+$x.sha}; $l+=''; $l+='**Full Changelog**: %REPO_URL%/compare/%PREV%...v%VER%'; [IO.File]::WriteAllLines((Join-Path $pwd 'changes.md'),[string[]]$l)"
if errorlevel 1 goto :fail

:addnotes
type changes.md >> release-notes.md
del changes.md

rem ---- Final check ----
echo.
echo ================ FILES CREATED ================
powershell -NoProfile -Command "Get-ChildItem Release-Files | ForEach-Object { '{0,9:N2} MB  {1}' -f ($_.Length/1MB), $_.Name }"
call :summary
echo.
echo ================ RELEASE NOTES ================
powershell -NoProfile -Command "[Console]::OutputEncoding=[Text.Encoding]::UTF8; Get-Content release-notes.md -Encoding UTF8"
echo ===============================================
echo.
choice /c PD /m "[P]ublish v%VER% to GitHub or [D]iscard"
if errorlevel 2 goto :discard

gh release view v%VER% >nul 2>nul
if errorlevel 1 goto :create
gh release upload v%VER% Release-Files/* --clobber
if errorlevel 1 goto :fail
gh release edit v%VER% --notes-file release-notes.md
if errorlevel 1 goto :fail
goto :done

:create
gh release create v%VER% Release-Files/* --target %SHA% --title "BinaryFetch %VER%" --notes-file release-notes.md
if errorlevel 1 goto :fail

:done
if exist release-notes.md del release-notes.md
echo.
echo Released v%VER%: %REPO_URL%/releases/tag/v%VER%
pause
exit /b 0

:discard
rmdir /s /q Release-Files
if exist release-notes.md del release-notes.md
echo Discarded. Nothing was published.
pause
exit /b 0

:buildfail
call :summary

:fail
echo Release failed.
pause
exit /b 1

:summary
echo.
echo ============= ERRORS AND WARNINGS =============
powershell -NoProfile -Command "foreach($k in 'error','warning'){ $p='\b'+$k+'( [A-Z]+\d+)?:|CMake '+$k; $m=@(Get-ChildItem build-logs\*.log | Select-String -Pattern $p | ForEach-Object { $_.Filename+': '+$_.Line.Trim() } | Select-Object -Unique); ('{0}S: {1}' -f $k.ToUpper(), $m.Count); $m | Select-Object -First 8 | ForEach-Object { '  '+$_ } }"
echo Full logs are in the build-logs folder.
exit /b 0

#BASH
main() {
    set -euo pipefail
    VER="$1"
    REPO_URL="$2"
    [[ "$VER" =~ ^[0-9]+(\.[0-9]+)*$ ]] || { echo "Use numbers and dots only, e.g. 1.0.0"; exit 1; }
    command -v cmake >/dev/null || { echo "Install cmake and a compiler in this distro first."; exit 1; }

    SRC="$PWD"
    OUT="$SRC/Release-Files"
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
    URL="$REPO_URL/releases/download/v$VER"
    block() { printf '### %s\n```bash\n' "$1"; shift; printf '%s\n' "$@"; printf '```\n\n'; }
    {
        printf '## Install\n\n'
        for f in "$OUT"/*.exe; do [ -f "$f" ] && printf '### Windows\nDownload and run `%s`.\n\n' "${f##*/}"; done
        for f in "$OUT"/*.deb; do [ -f "$f" ] && n="${f##*/}" && block "Ubuntu, Debian, Mint" "wget $URL/$n" "sudo apt install ./$n"; done
        # pacman -U on a web address wants a .sig file, so download first
        for f in "$OUT"/*.zst; do [ -f "$f" ] && n="${f##*/}" && block "Arch, CachyOS, Manjaro" "curl -LO $URL/$n" "sudo pacman -U ./$n"; done
        for f in "$OUT"/*.rpm; do [ -f "$f" ] && block "Fedora" "sudo dnf install $URL/${f##*/}"; done
        n="BinaryFetch-$VER-linux-$CPU.tar.gz"
        block "Other distros (portable)" "wget $URL/$n" "tar -xzf $n" "./binaryfetch"
        if [ -f "$SRC/flake.nix" ]; then
            block "NixOS" "nix --extra-experimental-features \"nix-command flakes\" profile install github:${REPO_URL#https://github.com/}/v$VER"
        fi
        printf 'After installing with a package, run `binaryfetch`.\n'
    } > "$SRC/release-notes.md"
}
main "$@"
