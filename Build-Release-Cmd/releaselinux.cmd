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

if not defined ARCH_DISTRO set "ARCH_DISTRO=archlinux"
if not defined UBUNTU_DISTRO set "UBUNTU_DISTRO=Ubuntu-22.04"

where gh >nul 2>nul || (echo Install GitHub CLI: winget install GitHub.cli& goto :fail)
gh auth status >nul 2>nul || (echo Sign in first: gh auth login& goto :fail)
git diff --quiet HEAD || (echo Commit and push your changes first.& goto :fail)
git fetch -q
git branch -r --contains HEAD | findstr . >nul || (echo Push your commits first.& goto :fail)

set "REPO_URL="
for /f "delims=" %%u in ('gh repo view --json url -q .url') do set "REPO_URL=%%u"
if not defined REPO_URL (echo Could not read the GitHub repository address.& goto :fail)

if exist release-work rmdir /s /q release-work
mkdir release-work || goto :fail
gh release view v%VER% >nul 2>nul
if errorlevel 1 goto :noexisting
gh release view v%VER% --json assets -q ".assets[].name" > release-work\existing.txt || goto :fail
gh release view v%VER% --json body -q .body > release-work\old.md || goto :fail
gh release download v%VER% -p SHA256SUMS-linux.txt -O release-work\old-sums.txt >nul 2>nul
:noexisting

if exist Build-Setup-Linux rmdir /s /q Build-Setup-Linux
set "LR=tr -d '\r' < Build-Release-Cmd/linux-release.sh | bash -s --"
set "RUN=%LR% build %VER% %VARIANT% Build-Setup-Linux"

rem Arch is optional and goes first, so the Ubuntu .tar.gz is kept
wsl -d %ARCH_DISTRO% true >nul 2>nul
if errorlevel 1 goto :ubuntu
wsl -d %ARCH_DISTRO% -u builder bash -c "%RUN%"
if errorlevel 1 goto :fail

:ubuntu
wsl -d %UBUNTU_DISTRO% bash -c "%RUN%"
if errorlevel 1 goto :fail
wsl -d %UBUNTU_DISTRO% bash -c "%LR% sums Build-Setup-Linux SHA256SUMS-linux.txt release-work"
if errorlevel 1 goto :fail
wsl -d %UBUNTU_DISTRO% bash -c "%LR% notes %VER% %REPO_URL% Build-Setup-Linux release-work release-notes.md"
if errorlevel 1 goto :fail

gh release view v%VER% >nul 2>nul
if errorlevel 1 goto :create
gh release upload v%VER% Build-Setup-Linux/* --clobber
if errorlevel 1 goto :fail
gh release edit v%VER% --notes-file release-notes.md
if errorlevel 1 goto :fail
goto :done

:create
for /f %%h in ('git rev-parse HEAD') do set "SHA=%%h"
gh release create v%VER% Build-Setup-Linux/* --target %SHA% --title "BinaryFetch %VER%" --notes-file release-notes.md --generate-notes
if errorlevel 1 goto :fail

:done
if exist release-notes.md del release-notes.md
if exist release-work rmdir /s /q release-work
echo.
echo Released v%VER%.
pause
exit /b 0

:fail
echo Release failed.
pause
exit /b 1