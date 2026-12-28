@echo off
setlocal
cd /d "%~dp0.."
set "VER=%~1"
if not defined VER set /p "VER=Version (example 1.0.0): "
if not defined VER goto :fail
if /i "%VER:~0,1%"=="v" set "VER=%VER:~1%"

set "VARIANT=%~2"
if defined VARIANT goto :variant_ok
choice /c NFB /m "Linux builds: [N]ormal only, [F]Fmpeg only, [B]oth"
if errorlevel 3 (set "VARIANT=both") else if errorlevel 2 (set "VARIANT=ffmpeg") else set "VARIANT=normal"
:variant_ok
if /i not "%VARIANT%"=="normal" if /i not "%VARIANT%"=="ffmpeg" if /i not "%VARIANT%"=="both" (echo Build type must be normal, ffmpeg or both.& goto :fail)

rem WSL distro names. Set these variables yourself if yours differ (see: wsl -l -q)
if not defined ARCH_DISTRO set "ARCH_DISTRO=archlinux"
if not defined UBUNTU_DISTRO set "UBUNTU_DISTRO=Ubuntu-22.04"

where gh >nul 2>nul || (echo Install GitHub CLI: winget install GitHub.cli& goto :fail)
gh auth status >nul 2>nul || (echo Sign in first: gh auth login& goto :fail)

rem Repository address comes from GitHub, so forks and renames work
set "REPO_URL="
for /f "delims=" %%u in ('gh repo view --json url -q .url') do set "REPO_URL=%%u"
if not defined REPO_URL (echo Could not read the GitHub repository address.& goto :fail)
rem The release tag needs a commit that GitHub already has. Nothing is committed or pushed here.
git fetch -q
set "SHA="
for /f %%h in ('git rev-parse HEAD') do set "SHA=%%h"
git branch -r --contains HEAD 2>nul | findstr . >nul && goto :shaok
echo Note: your latest commit is not on GitHub, so the tag will use the last pushed one.
set "SHA="
for /f %%h in ('git merge-base HEAD "@{upstream}"') do set "SHA=%%h"
if not defined SHA for /f %%h in ('git rev-parse origin/HEAD') do set "SHA=%%h"
if not defined SHA (echo No pushed commit found for the release tag.& goto :fail)
:shaok


findstr /r /c:"CONFIG_MODE *= *ConfigMode::Production" src\BinaryFetch\cpp\main.cpp >nul || (echo Set CONFIG_MODE to Production in main.cpp first.& goto :fail)
wsl -d %ARCH_DISTRO% -u root true >nul 2>nul || (echo Arch is missing. Run: wsl --install -d archlinux& goto :fail)
wsl -d %UBUNTU_DISTRO% true >nul 2>nul || (echo Ubuntu is missing. Run: wsl --install -d Ubuntu-22.04& goto :fail)

<nul set /p "=%VER%">Build-Release-Cmd\VERSION

:nixcheck
echo === NixOS check ===
wsl -d %UBUNTU_DISTRO% bash Build-Release-Cmd/nix-check.sh
if errorlevel 1 goto :fail

echo === Preparing Arch and Ubuntu tools ===
wsl -d %ARCH_DISTRO% -u root bash -c "pacman -Syu --noconfirm --needed base-devel cmake nasm curl; id builder >/dev/null 2>&1 || useradd -m builder"
if errorlevel 1 goto :fail
wsl -d %UBUNTU_DISTRO% -u root bash -c "apt-get update && apt-get install -y build-essential cmake rpm nasm curl xz-utils"
if errorlevel 1 goto :fail

if exist Release-Files rmdir /s /q Release-Files
mkdir Release-Files || goto :fail
if exist build-logs rmdir /s /q build-logs
mkdir build-logs || goto :fail

if exist release-work rmdir /s /q release-work
mkdir release-work || goto :fail
gh release view v%VER% >nul 2>nul
if errorlevel 1 goto :noexisting
gh release view v%VER% --json assets -q ".assets[].name" > release-work\existing.txt || goto :fail
gh release view v%VER% --json body -q .body > release-work\old.md || goto :fail
gh release download v%VER% -p SHA256SUMS.txt -O release-work\old-sums.txt >nul 2>nul
:noexisting

echo === Windows ===
powershell -NoProfile -Command "cmd /c 'Build-Release-Cmd\build-setup.cmd %VER% < nul 2>&1' | Tee-Object -FilePath build-logs\windows.log; exit $LASTEXITCODE"
if errorlevel 1 goto :buildfail
copy /y "Build-Setup\*%VER%*" Release-Files\ >nul || goto :buildfail
if not exist "Release-Files\*.exe" (echo Windows installer was not created.& goto :buildfail)

set "LR=tr -d '\r' < Build-Release-Cmd/release.cmd | sed '1,/^#BASH$/d' | bash -s --"
set "RUN=set -o pipefail; %LR% build %VER% %VARIANT% Release-Files"

rem Arch goes first, so the Ubuntu .tar.gz is the one kept
echo === Arch ===
wsl -d %ARCH_DISTRO% -u builder bash -c "%RUN% 2>&1 | tee build-logs/arch.log"
if errorlevel 1 goto :buildfail
if not exist "Release-Files\*.zst" (echo Arch package was not created.& goto :buildfail)

echo === Ubuntu ===
wsl -d %UBUNTU_DISTRO% bash -c "%RUN% 2>&1 | tee build-logs/ubuntu.log"
if errorlevel 1 goto :buildfail
wsl -d %UBUNTU_DISTRO% bash -c "%LR% sums Release-Files SHA256SUMS.txt release-work"
if errorlevel 1 goto :fail

rem ---- What's Changed and contributors, added under the install commands ----
set "PREV="
for /f "delims=" %%t in ('gh release list --exclude-drafts --limit 30 --json tagName -q ".[].tagName"') do if not defined PREV if /i not "%%t"=="v%VER%" set "PREV=%%t"
set "PREVARG="
if defined PREV set "PREVARG=-f previous_tag_name=%PREV%"
gh api repos/{owner}/{repo}/releases/generate-notes -f tag_name=v%VER% -f target_commitish=%SHA% %PREVARG% -q .body > release-work\changes.md
if errorlevel 1 goto :fail

rem GitHub lists only pull requests. Without any, list the commits instead.
findstr /c:"What's Changed" release-work\changes.md >nul && goto :addnotes
if not defined PREV goto :addnotes
powershell -NoProfile -Command "[Console]::OutputEncoding=[Text.Encoding]::UTF8; $c=(gh api 'repos/{owner}/{repo}/compare/%PREV%...%SHA%' | ConvertFrom-Json).commits; $l=@('## What''s Changed'); foreach($x in $c){$who=if($x.author){'@'+$x.author.login}else{$x.commit.author.name}; $l+='* '+$x.commit.message.Split([char]10)[0]+' by '+$who+' in '+$x.sha}; $l+=''; $l+='**Full Changelog**: %REPO_URL%/compare/%PREV%...v%VER%'; [IO.File]::WriteAllLines((Join-Path $pwd 'release-work\changes.md'),[string[]]$l)"
if errorlevel 1 goto :fail

:addnotes
wsl -d %UBUNTU_DISTRO% bash -c "%LR% notes %VER% %REPO_URL% Release-Files release-work release-notes.md"
if errorlevel 1 goto :fail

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
rem Upload notes with Linux line endings, so copied commands carry no hidden carriage return
powershell -NoProfile -Command "$p=Join-Path $pwd 'release-notes.md'; [IO.File]::WriteAllText($p, [IO.File]::ReadAllText($p).Replace([string][char]13,''))"
if errorlevel 1 goto :fail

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
if exist release-work rmdir /s /q release-work
echo.
echo Released v%VER%: %REPO_URL%/releases/tag/v%VER%
pause
exit /b 0

:discard
rmdir /s /q Release-Files
if exist release-notes.md del release-notes.md
if exist release-work rmdir /s /q release-work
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
# Linux side, run inside WSL or Linux. releaselinux.cmd and release.sh use this part too.
# CMake option that switches the bundled FFmpeg on or off
FFMPEG_OPTION=BF_BUNDLE_FFMPEG

build() {
    VER="$1"; VARIANT="${2,,}"; OUT="$3"
    [[ "$VER" =~ ^[0-9]+(\.[0-9]+)*$ ]] || { echo "Use numbers and dots only, e.g. 1.0.0"; exit 1; }
    case "$VARIANT" in
        normal|ffmpeg) VARIANTS=("$VARIANT") ;;
        both)          VARIANTS=(normal ffmpeg) ;;
        *) echo "Build type must be normal, ffmpeg or both"; exit 1 ;;
    esac
    command -v cmake >/dev/null || { echo "Install cmake and a compiler in this distro first."; exit 1; }

    SRC="$PWD"
    mkdir -p "$OUT"; OUT="$(cd "$OUT" && pwd)"
    TMP="$(mktemp -d)"          # build inside Linux: avoids Windows drive permission errors
    trap 'rm -rf "$TMP"' EXIT
    cp "$SRC/Icon & License/license.txt" "$TMP/license.txt"
    CPU="$(uname -m)"

    # Bundled FFmpeg: must be built before CMake configures
    if [[ " ${VARIANTS[*]} " == *" ffmpeg "* ]]; then
        bash "$SRC/Build-Release-Cmd/build-ffmpeg.sh"
        FFVER="$(tr -d '[:space:]' < "$SRC/Build-Release-Cmd/FFMPEG_VERSION")"
        cp "$SRC/build-linux/ffmpeg/ffmpeg-$FFVER.tar.xz" "$OUT/"
    fi
    cp -r "$SRC/Icon & License/THIRD_PARTY_LICENSES" "$TMP/"

    for v in "${VARIANTS[@]}"; do package "$v"; done
}

# Builds one variant and makes every package this distro can make
package() {
    local v="$1" name=binaryfetch other=binaryfetch-ffmpeg title=BinaryFetch flag=OFF
    if [ "$v" = ffmpeg ]; then name=binaryfetch-ffmpeg; other=binaryfetch; title=BinaryFetch-ffmpeg; flag=ON; fi
    local W="$TMP/$v"; mkdir -p "$W"
    echo "--- $name ---"

    cmake -S "$SRC" -B "$W/build" -DCMAKE_BUILD_TYPE=Release "-D$FFMPEG_OPTION=$flag" 2>&1 | tee "$W/configure.log"
    if grep -q "Manually-specified variables were not used" "$W/configure.log"; then
        echo "error: CMakeLists.txt ignores $FFMPEG_OPTION, so both builds would be the same."
        echo "error: fix FFMPEG_OPTION after the #BASH line in Build-Release-Cmd/release.cmd."
        exit 1
    fi
    cmake --build "$W/build" --parallel "$(nproc)"
    cp "$W/build/bin/Release/BinaryFetch" "$W/binaryfetch"
    cp "$TMP/license.txt" "$W/"
    cp -r "$TMP/THIRD_PARTY_LICENSES" "$W/"
    [ "$v" = ffmpeg ] || rm -rf "$W/THIRD_PARTY_LICENSES/FFmpeg"   # not shipped in this build

    tar -czf "$OUT/$title-$VER-linux-$CPU.tar.gz" -C "$W" binaryfetch license.txt THIRD_PARTY_LICENSES

    if command -v dpkg-deb >/dev/null; then
        local DEB DEPS="libc6, libstdc++6" G
        DEB="$(dpkg --print-architecture)"
        install -Dm755 "$W/binaryfetch" "$W/deb/usr/bin/binaryfetch"
        install -Dm644 "$W/license.txt" "$W/deb/usr/share/doc/$name/copyright"
        cp -r "$W/THIRD_PARTY_LICENSES" "$W/deb/usr/share/doc/$name/"
        mkdir -p "$W/deb/DEBIAN"
        if command -v objdump >/dev/null; then   # record the oldest glibc that can run it
            G="$(objdump -T "$W/binaryfetch" | grep -o 'GLIBC_[0-9][0-9.]*' | sed 's/GLIBC_//' | sort -Vu | tail -1)"
            [ -z "$G" ] || DEPS="libc6 (>= $G), libstdc++6"
        fi
        {
            printf '%s\n' "Package: $name" "Version: $VER" "Architecture: $DEB" \
                "Maintainer: BinaryFetch maintainers" "Depends: $DEPS" \
                "Conflicts: $other" "Replaces: $other"
            [ "$v" = ffmpeg ] || echo "Suggests: ffmpeg"
            echo "Description: System information and hardware monitoring tool"
        } > "$W/deb/DEBIAN/control"
        dpkg-deb --root-owner-group --build "$W/deb" "$OUT/${name}_${VER}_$DEB.deb"
    else
        echo "Skipped .deb (dpkg-deb not found)"
    fi

    if command -v makepkg >/dev/null && [ "$(id -u)" -ne 0 ]; then
        local OPT=""
        [ "$v" = ffmpeg ] || OPT="optdepends=('ffmpeg: video support')"
        mkdir "$W/arch"
        cp -r "$W/binaryfetch" "$W/license.txt" "$W/THIRD_PARTY_LICENSES" "$W/arch/"
        cat > "$W/arch/PKGBUILD" <<PKG
pkgname=$name
pkgver=$VER
pkgrel=1
pkgdesc="System information and hardware monitoring tool"
arch=('$CPU')
license=('custom')
depends=('glibc' 'gcc-libs')
$OPT
conflicts=('$other')
options=('!strip' '!debug')
package() {
    install -Dm755 "\$startdir/binaryfetch" "\$pkgdir/usr/bin/binaryfetch"
    install -Dm644 "\$startdir/license.txt" "\$pkgdir/usr/share/licenses/$name/license.txt"
    cp -r "\$startdir/THIRD_PARTY_LICENSES" "\$pkgdir/usr/share/licenses/$name/"
}
PKG
        (cd "$W/arch" && PKGDEST="$OUT" PKGEXT=.pkg.tar.zst makepkg -f --nodeps)
    else
        echo "Skipped Arch package (needs makepkg and a normal user)"
    fi

    if command -v rpmbuild >/dev/null; then
        cat > "$W/$name.spec" <<SPEC
Name: $name
Version: $VER
Release: 1
Summary: System information and hardware monitoring tool
License: See license.txt
Conflicts: $other
%description
System information and hardware monitoring tool.
%install
install -Dm755 $W/binaryfetch %{buildroot}/usr/bin/binaryfetch
mkdir -p %{buildroot}/usr/share/doc/$name
cp -r $W/THIRD_PARTY_LICENSES %{buildroot}/usr/share/doc/$name/
%files
/usr/bin/binaryfetch
/usr/share/doc/$name
SPEC
        rpmbuild -bb "$W/$name.spec" --define "_topdir $W/rpm" \
            --define "debug_package %{nil}" --define "__strip /bin/true"
        cp "$W"/rpm/RPMS/*/*.rpm "$OUT/"
    else
        echo "Skipped .rpm (rpmbuild not found)"
    fi
}

# Checksums for the new files, keeping lines for files already on the release
sums() {
    local out="$1" file="$2" work tmp
    work="$(cd "$3" && pwd)"; tmp="$(mktemp)"
    cd "$out"
    rm -f "$file"
    sha256sum -- * > "$tmp"
    if [ -s "$work/old-sums.txt" ]; then
        tr -d '\r' < "$work/old-sums.txt" | awk 'NR==FNR {seen[$2]=1; next} !($2 in seen)' "$tmp" - > "$tmp.old"
        cat "$tmp.old" >> "$tmp"; rm -f "$tmp.old"
    fi
    cp "$tmp" "$file"; rm -f "$tmp"
}

block() { printf '### %s\n```bash\n' "$1"; shift; printf '%s\n' "$@"; printf '```\n\n'; }

# First file name in $ASSETS matching a pattern (empty if none)
find_asset() { grep -m1 -E "$1" <<<"$ASSETS" || true; }

# Install commands for one variant, only for packages that exist
linux_section() {
    local name="$1" title="$2" v="${VER//./\\.}" deb zst rpm tgz erase=""
    deb="$(find_asset "^${name}_${v}_.*\.deb$")"
    zst="$(find_asset "^${name}-${v}-.*\.pkg\.tar\.zst$")"
    rpm="$(find_asset "^${name}-${v}-.*\.rpm$")"
    tgz="$(find_asset "^${title}-${v}-linux-.*\.tar\.gz$")"
    [ -z "$deb" ] || block "Ubuntu, Debian, Mint" "wget $URL/$deb" "sudo apt install ./$deb"
    # pacman -U on a web address wants a .sig file, so download first
    [ -z "$zst" ] || block "Arch, CachyOS, Manjaro" "curl -LO $URL/$zst" "sudo pacman -U ./$zst"
    # lets dnf swap one variant for the other
    [ "$BOTH" = 0 ] || erase="--allowerasing "
    [ -z "$rpm" ] || block "Fedora" "sudo dnf install $erase$URL/$rpm"
    [ -z "$tgz" ] || block "Other distros (portable)" "wget $URL/$tgz" "tar -xzf $tgz" "./binaryfetch"
}

install_block() {
    local exe normal ffmpeg v="${VER//./\\.}"
    exe="$(find_asset '\.exe$')"
    normal="$(find_asset "^(binaryfetch[-_]|BinaryFetch-)${v}[-_]")"
    ffmpeg="$(find_asset "^(binaryfetch|BinaryFetch)-ffmpeg[-_]${v}[-_]")"
    BOTH=0; [ -z "$normal" ] || [ -z "$ffmpeg" ] || BOTH=1

    printf '<!-- install:start -->\n## Install\n\n'
    [ -z "$exe" ] || printf '### Windows\nDownload and run `%s`.\n\n' "$exe"
    [ "$BOTH" = 0 ] || printf 'Linux has two builds. Install one of them.\n\n'
    if [ -n "$normal" ]; then
        printf '## Linux: binaryfetch\n\nUses the FFmpeg installed on your system for video.\n\n'
        linux_section binaryfetch BinaryFetch
        if [ -f flake.nix ]; then
            block "NixOS" "nix --extra-experimental-features \"nix-command flakes\" profile add \"git+$REPO_URL?ref=refs/tags/v$VER\""
        fi
    fi
    if [ -n "$ffmpeg" ]; then
        printf '## Linux: binaryfetch-ffmpeg\n\nFFmpeg is included.\n\n'
        linux_section binaryfetch-ffmpeg BinaryFetch-ffmpeg
    fi
    printf 'After installing with a package, run `binaryfetch`.\n<!-- install:end -->\n'
}

# Swaps a marked block inside $1 with the file $3. Text outside the markers is kept.
replace_block() {
    awk -v s="<!-- $2:start -->" -v e="<!-- $2:end -->" -v f="$3" '
        $0==s {while ((getline line < f) > 0) print line; skip=1}
        !skip {print}
        $0==e {skip=0}' "$1"
}

notes() {
    VER="$1"; REPO_URL="$2"; local out="$3" work="$4" dest="$5" body
    URL="$REPO_URL/releases/download/v$VER"
    # Files being uploaded now, plus files already on the release
    ASSETS="$( { ls "$out"; cat "$work/existing.txt" 2>/dev/null || true; } | tr -d '\r' | sort -u)"
    install_block > "$work/install.md"
    [ ! -s "$work/changes.md" ] || { echo '<!-- changes:start -->'; tr -d '\r' < "$work/changes.md"; echo; echo '<!-- changes:end -->'; } > "$work/changes.block"

    body="$work/body.md"
    if [ -s "$work/old.md" ]; then
        tr -d '\r' < "$work/old.md" > "$body"
        if grep -qx '<!-- install:start -->' "$body"; then
            replace_block "$body" install "$work/install.md" > "$body.new"
        else
            { cat "$work/install.md"; echo; cat "$body"; } > "$body.new"
        fi
        mv "$body.new" "$body"
        if [ -s "$work/preview.md" ]; then
            if grep -qx '<!-- preview:start -->' "$body"; then
                replace_block "$body" preview "$work/preview.md" > "$body.new"
            else
                { cat "$work/preview.md"; echo; cat "$body"; } > "$body.new"
            fi
            mv "$body.new" "$body"
        fi
        if [ -s "$work/changes.block" ] && grep -qx '<!-- changes:start -->' "$body"; then
            replace_block "$body" changes "$work/changes.block" > "$body.new"; mv "$body.new" "$body"
        fi
    else
        cat "$work/preview.md" "$work/install.md" "$work/changes.block" > "$body" 2>/dev/null || true
    fi
    cp "$body" "$dest"
}

main() {
    set -euo pipefail
    local cmd="$1"; shift
    "$cmd" "$@"
}
main "$@"