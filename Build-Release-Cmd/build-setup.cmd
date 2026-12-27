@echo off
setlocal
cd /d "%~dp0.."

set "VER=%~1"
if not defined VER set /p "VER=Version (example 1.9.0): "
if not defined VER goto :fail

if not exist "Icon & License\license.txt" (echo Missing: Icon ^& License\license.txt& goto :fail)
if not exist "Icon & License\BinaryFetch.ico" (echo Missing: Icon ^& License\BinaryFetch.ico& goto :fail)

call Build-Release-Cmd\build.cmd nopause
if errorlevel 1 goto :fail

if not exist Build-Setup mkdir Build-Setup

rem Portable zip
powershell -NoProfile -Command "Compress-Archive -Force -Path 'build\bin\Release\BinaryFetch.exe','Icon & License\license.txt' -DestinationPath 'Build-Setup\BinaryFetch-%VER%-portable.zip'"
if errorlevel 1 goto :fail

rem Installer: use whatever Inno Setup this PC has, newest first
set "ISCC="
rem 1. Ask the registry where it was installed (works on any drive)
for %%v in (7 6 5) do for %%k in ("HKLM\SOFTWARE" "HKLM\SOFTWARE\WOW6432Node" "HKCU\SOFTWARE") do (
    for /f "tokens=2,*" %%a in ('reg query "%%~k\Microsoft\Windows\CurrentVersion\Uninstall\Inno Setup %%v_is1" /v InstallLocation 2^>nul ^| find "InstallLocation"') do (
        if not defined ISCC if exist "%%~bISCC.exe" set "ISCC=%%~bISCC.exe"
    )
)
rem 2. Usual folders
for %%v in (7 6 5) do for %%d in ("%ProgramFiles%" "%ProgramW6432%" "%ProgramFiles(x86)%" "%LOCALAPPDATA%\Programs") do (
    if not defined ISCC if exist "%%~d\Inno Setup %%v\ISCC.exe" set "ISCC=%%~d\Inno Setup %%v\ISCC.exe"
)
rem 3. PATH
if not defined ISCC for %%i in (ISCC.exe) do set "ISCC=%%~$PATH:i"
if not defined ISCC (echo Inno Setup not found. Get it from https://jrsoftware.org/isdl.php& goto :fail)
echo Using "%ISCC%"

"%ISCC%" /DAppVersion=%VER% /O"%CD%\Build-Setup" "installer\BinaryFetch.iss"
if errorlevel 1 goto :fail

echo.
echo Done. Files are in %CD%\Build-Setup
pause
exit /b 0

:fail
echo Setup build failed.
pause
exit /b 1
