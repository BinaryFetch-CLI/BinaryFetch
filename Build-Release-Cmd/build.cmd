@echo off
setlocal
cd /d "%~dp0.."

set "CMAKE=cmake"
where cmake >nul 2>nul
if not errorlevel 1 goto :found

set "CMAKE="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -find **\cmake.exe`) do set "CMAKE=%%i"
if not defined CMAKE (echo CMake not found. Install Visual Studio with "Desktop development with C++".& goto :fail)

:found
"%CMAKE%" -S . -B build -A x64
if errorlevel 1 goto :fail
"%CMAKE%" --build build --config Release --parallel
if errorlevel 1 goto :fail

echo.
echo Built: %CD%\build\bin\Release\BinaryFetch.exe
rem build-setup.cmd passes "nopause": build only, don't run
if /i "%~1"=="nopause" exit /b 0

echo.
echo Running BinaryFetch...
echo.
"%CD%\build\bin\Release\BinaryFetch.exe"
echo.
pause
exit /b 0

:fail
echo Build failed.
if /i not "%~1"=="nopause" pause
exit /b 1
