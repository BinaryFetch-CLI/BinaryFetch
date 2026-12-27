# Agent.md: instructions for AI assistants

you're contributing to BinaryFetch, a C++17 system information CLI for Windows and Linux.

## Read these first

Read them in this order **before editing any file**:

1. `Docs/architecture.md`: how the program fits together
2. `src/BinaryFetch/docs/Json_rules.md`: the shape of every config block
3. `CMakeLists.txt`: which files are built on each OS
4. `build.sh`: Linux build and run
5. `build.md`: build, test and release guide
6. `build.cmd`: Windows build and run

Then read `CONTRIBUTING.md` and the source files you plan to change. If a file is missing or disagrees with the code, tell the contributor. The code is the truth.

## Before you edit

- Explain your plan in a few lines and wait for the contributor to agree.
- Stick to one feature. Several bug fixes may go together.
- Ask if the request is unclear. Don't guess.

## While you edit

- Keep changes small. Don't reformat or refactor unrelated code.
- Windows code goes in `src/BinaryFetch/cpp/windows/`, Linux code in `src/BinaryFetch/cpp/Linux/`.
- Never include platform headers in `src/BinaryFetch/cpp/neutral/` or `PixelEncoders.h`.
- A new module must be added to `CMakeLists.txt`.
- A new config key must follow `Json_rules.md`, have a safe default and be added to the default `.jsonc`.
- Keep `CONFIG_MODE` set to `ConfigMode::Production` in the final change.
- Ask before adding a dependency.

## Never

- Edit `LICENSE` or `Icon & License/license.txt`.
- Commit, push or open a pull request unless the contributor asks.
- Commit build folders, binaries or personal data.
- Say something was built or tested when it wasn't.

## Before you finish

1. Build with `./build.sh` (Linux) or `build.cmd nopause` (Windows). `build.sh` also runs the program.
2. Say what you tested, what you couldn't test, and which files changed.
3. Update the docs if behaviour changed.
4. Suggest a commit message ending with the disclosure line:

```
fix: short description

Model: <optional>
Agent: <optional>
@AI-disclosure
```
