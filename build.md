# Building BinaryFetch

A short guide for contributors and testers.

## Windows

### 1. Install these once
- **Visual Studio** with **Desktop development with C++**
- **CMake** (Visual Studio already includes it)
- **Inno Setup**, only if you want to make an installer: https://jrsoftware.org/isdl.php

### 2. Build and run
Double-click `build.cmd`, or type in a terminal from the project folder:
```bat
build.cmd
```
The app is created at `build\bin\Release\BinaryFetch.exe` and starts automatically.

### 3. Check the config mode (don't skip this)
In `src\BinaryFetch\cpp\main.cpp`, find:
```cpp
ConfigMode CONFIG_MODE = ConfigMode::Production; // ← switch as needed
ConfigManager config(CONFIG_MODE);
```
This line decides **which config file BinaryFetch reads**.

| Mode | Reads this file | Use it when |
|---|---|---|
| `Dev` | `src\BinaryFetch\resources\Dev_jsonc\Dev_BinaryFetch_Config.jsonc` | You want to experiment. It is never put inside the `.exe`. |
| `ReleaseSource` | `src\BinaryFetch\resources\Default_JSON_theme_windows_RC\Default_BinaryFetch_Config.jsonc` | You are editing the default that ships to users. Rebuild so it gets into the `.exe`. |
| `Production` | `C:\Users\Public\BinaryFetch\BinaryFetch_Config.jsonc` | Normal use and releases. |

In `Production`, a missing config is recreated from the copy inside the `.exe`. An existing one is **never overwritten**.

So if you changed the default and see no difference, rename the file in `C:\Users\Public\BinaryFetch\` and run again.

> **Before packaging or committing, set the mode back to `Production`.**

### 4. Make the installer and zip
```bat
build-setup.cmd 1.0.0
```
Change `1.0.0` to your version. Both files appear in the `Build-Setup` folder.

## Linux

The Linux version uses a temporary file, `Linux_test_main.cpp`. It will be combined with `main.cpp` later.

```bash
sudo apt install build-essential cmake   # once (Ubuntu or Debian)
chmod +x build.sh                        # once
./build.sh                               # build and run
```
The app is at `build-linux/bin/Release/BinaryFetch`.

There is no Linux installer yet. To share it, zip that file together with `Icon & License/license.txt`.

## Testers: what to check
- [ ] The app starts without errors.
- [ ] Your PC's details look correct.
- [ ] Editing the config changes the output.
- [ ] Windows: the installer installs and uninstalls properly.

## If something goes wrong
- **Strange build error:** delete the `build` (or `build-linux`) folder and build again.
- **Config changes ignored:** check the mode in step 3.
- **Reporting a bug:** send your OS, PC parts, config mode and the full error text.