# Building and Releasing BinaryFetch

For contributors, testers and maintainers.

## Contents
1. [Project layout](#1-project-layout)
2. [Build on Windows](#2-build-on-windows)
3. [Config modes](#3-config-modes-windows)
4. [Build on Linux](#4-build-on-linux)
5. [Package](#5-package)
6. [Release from Windows](#6-release-from-windows)
7. [Automatic releases](#7-automatic-releases-with-github-actions)
8. [Testing](#8-testing-checklist)
9. [Troubleshooting](#9-troubleshooting)
10. [Contributing](#10-contributing)

## 1. Project layout
| Path | What it is |
|---|---|
| `CMakeLists.txt` | Build rules for both systems |
| `src/BinaryFetch/cpp/` | Source code (`windows/`, `Linux/`) |
| `src/BinaryFetch/include/` | Headers |
| `src/BinaryFetch/dependencies/` | NVAPI, stb_image, NVML |
| `src/BinaryFetch/resources/` | Config files and Windows resources |
| `Build-Release-Cmd/build.cmd`, `build.sh` | Build and run |
| `Build-Release-Cmd/build-setup.cmd`, `build-setup.sh` | Make release packages |
| `installer/BinaryFetch.iss` | Windows installer script |
| `Icon & License/` | Icon and license |

## 2. Build on Windows
Install once:
- Visual Studio with **Desktop development with C++**
- CMake 3.20 or newer (the Visual Studio copy works)
- Inno Setup, only for packaging: https://jrsoftware.org/isdl.php

```bat
Build-Release-Cmd\build.cmd            :: build and run
Build-Release-Cmd\build.cmd nopause    :: build only
```
Output: `build\bin\Release\BinaryFetch.exe`

Debug build:
```bat
cmake -S . -B build -A x64
cmake --build build --config Debug
```

## 3. Config modes (Windows)
In `src\BinaryFetch\cpp\main.cpp`:
```cpp
ConfigMode CONFIG_MODE = ConfigMode::Production; // ← switch as needed
ConfigManager config(CONFIG_MODE);
```
| Mode | Config file used | Purpose |
|---|---|---|
| `Dev` | `src\BinaryFetch\resources\Dev_jsonc\Dev_BinaryFetch_Config.jsonc` | Experiments. Never embedded in the `.exe`. |
| `ReleaseSource` | `src\BinaryFetch\resources\Default_JSON_theme_windows_RC\Default_BinaryFetch_Config.jsonc` | Editing the shipping default. Rebuild to embed it. |
| `Production` | `C:\Users\Public\BinaryFetch\BinaryFetch_Config.jsonc` | Releases. |

`Production` recreates a missing config from the `.exe` and **never overwrites** an existing one. To see a new default, rename your old file.

**Always set `Production` before releasing.**

## 4. Build on Linux
The entry point is currently `Linux_test_main.cpp`. It will later be merged into `main.cpp`.

```bash
sudo apt install build-essential cmake                # Ubuntu, Debian
sudo pacman -S --needed base-devel cmake              # Arch
./Build-Release-Cmd/build.sh            # build and run
./Build-Release-Cmd/build.sh nopause    # build only
```
Output: `build-linux/bin/Release/BinaryFetch`

## 5. Package
| System | Command | Creates in `Build-Setup/` |
|---|---|---|
| Windows | `Build-Release-Cmd\build-setup.cmd 1.0.0` | Installer `.exe`, portable `.zip` |
| Ubuntu, Debian | `./Build-Release-Cmd/build-setup.sh 1.0.0` | `.tar.gz`, `.deb`, checksums |
| Arch | `./Build-Release-Cmd/build-setup.sh 1.0.0` | `.tar.gz`, `.pkg.tar.zst`, checksums |

Run the Arch step as a normal user, not root. Build Linux releases on the oldest system you support, because newer builds may not start on older ones.

## 6. Release from Windows
Windows cannot build the Linux packages with `build-setup.cmd`. Use **WSL** (Linux inside Windows).

### Set up WSL once
In an administrator terminal:
```bat
wsl --install -d Ubuntu-22.04
```
Restart if asked, open Ubuntu, create a user, then:
```bash
sudo apt update && sudo apt install build-essential cmake
```

### Every release
1. Set the config mode to `Production`, commit and push.
2. Delete old files in `Build-Setup\`.
3. Windows packages:
   ```bat
   Build-Release-Cmd\build-setup.cmd 1.0.0
   ```
4. Linux packages, from the same project folder:
   ```bat
   wsl -d Ubuntu-22.04 bash ./Build-Release-Cmd/build-setup.sh 1.0.0
   ```
5. Publish. Either open GitHub, **Releases**, **Draft a new release**, create tag `v1.0.0` and drag in the files, or use GitHub CLI (https://cli.github.com):
   ```bat
   gh auth login
   gh release create v1.0.0 Build-Setup/* --title "BinaryFetch 1.0.0" --generate-notes
   ```

The Arch package needs Arch (a second WSL distro or GitHub Actions). Arch users can use the `.tar.gz` meanwhile.

## 7. Automatic releases with GitHub Actions
GitHub can build both systems for you. Save as `.github/workflows/release.yml`. If you already have a release workflow, merge the two so a tag doesn't publish twice.

```yaml
name: Release
on:
  push:
    tags: ['v*']
permissions:
  contents: write
jobs:
  windows:
    runs-on: windows-latest
    steps:
      - uses: actions/checkout@v4
      - run: choco install innosetup -y --no-progress
      - shell: cmd
        run: |
          set "V=%GITHUB_REF_NAME:~1%"
          call Build-Release-Cmd\build-setup.cmd %V% < nul
      - uses: actions/upload-artifact@v4
        with:
          name: windows
          path: Build-Setup/*
  linux:
    runs-on: ubuntu-22.04
    steps:
      - uses: actions/checkout@v4
      - run: bash ./Build-Release-Cmd/build-setup.sh "${GITHUB_REF_NAME#v}"
      - uses: actions/upload-artifact@v4
        with:
          name: linux
          path: Build-Setup/*
  publish:
    needs: [windows, linux]
    runs-on: ubuntu-latest
    steps:
      - uses: actions/download-artifact@v4
        with:
          path: files
          merge-multiple: true
      - run: gh release create "$GITHUB_REF_NAME" files/* --generate-notes
        env:
          GH_TOKEN: ${{ github.token }}
          GH_REPO: ${{ github.repository }}
```
Then release with:
```bat
git tag v1.0.0
git push origin v1.0.0
```
The dependency folders must be committed to the repository for this to work.

## 8. Testing checklist
- [ ] Clean build (delete `build/` or `build-linux/` first).
- [ ] App starts and exits without errors.
- [ ] Hardware and system details are correct.
- [ ] Config changes take effect.
- [ ] Windows: images, GIF, video and ASCII art display.
- [ ] Windows installer installs and uninstalls.
- [ ] Packages work on a PC without development tools.

## 9. Troubleshooting
| Problem | Fix |
|---|---|
| CMake not found | Install it, or add the Visual Studio C++ workload |
| Inno Setup not found | Install it and run again |
| `$'\r': command not found` | The `.sh` file has Windows line endings (see below) |
| `Permission denied` on Linux | `chmod +x Build-Release-Cmd/*.sh` |
| Strange CMake errors | Delete the build folder and rebuild |
| File not found only on Linux | Check capital letters in paths |

Keep shell scripts in Linux format with this line in `.gitattributes`:
```text
*.sh text eol=lf
```

## 10. Contributing
- Add new files to the correct platform list in `CMakeLists.txt`.
- Don't commit `build/`, `build-linux/` or `Build-Setup/`.
- In bug reports, include your OS, terminal, CPU, GPU, config mode and full error text.
