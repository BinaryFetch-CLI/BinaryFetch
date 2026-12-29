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

set "LR=tr -d '\r' < Build-Release-Cmd/linux-release.sh | bash -s --"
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
set "SHA="
for /f %%h in ('git rev-parse HEAD') do set "SHA=%%h"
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