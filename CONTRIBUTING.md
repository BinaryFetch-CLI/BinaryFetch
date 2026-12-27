# Contributing to BinaryFetch

Welcome, and thank you for being here. BinaryFetch is now open to contributions. Code, docs, bug reports, themes and ideas all help.

## New to open source? You're welcome here

Beginners can make mistakes. That's okay, and we appreciate that you tried. If something goes wrong with your contribution, a maintainer will tell you and explain what needs to change or improvement.

## Core rules

1. **One feature per pull request.** Several bug fixes can be submitted together.
2. **Do not edit the license files** (`LICENSE`, `Icon & License/license.txt`).
3. **Test what you change**, and say which OS and terminal you used. If you could only test one OS, just tell us.
4. **Keep OS code separate.** Use `cpp/windows/` or `cpp/Linux/`. Nothing in `cpp/neutral/` may include platform headers.
5. **Don't break user configs.** New settings need safe defaults.
6. **Don't commit build output**, caches or personal data.
7. **Be kind.** Follow the [Code of Conduct](CODE_OF_CONDUCT.md).

Planning something big? Open an issue first, so your time isn't wasted.

## How to contribute

1. Fork the repository.
2. Create a branch from `Linux-Dev`, such as `feat/battery-health` or `fix/gif-flicker`.
3. Make your change, then build it (see [build.md](build.md)).
4. Commit with a clear message, such as `fix: stop GIF flicker on resize`.
5. Open a pull request into `Linux-Dev`. Describe what changed, why, and how you tested it.

## Using AI

Using AI is okay. You are still responsible for the code, so read it and test it.

**Before the AI edits any file, give it [Agent.md](Agent.md).**

If you used AI, end **each** of those commit messages with this line:

```
@AI-disclosure
```

For example:

```bash
git commit -m "fix: stop GIF flicker on resize" -m "@AI-disclosure"
```

Naming the model and agent is optional but recommended:

```bash
git commit -m "fix: stop GIF flicker on resize" -m "Model: <model name>
Agent: <agent name>
@AI-disclosure"
```

## Reporting bugs

Open an issue with your OS, terminal, BinaryFetch version, steps to reproduce, and a screenshot or config if it helps. Remove IP addresses, MAC addresses and serial numbers first.

## License

Your contributions are shared under the project's [MIT License](LICENSE).
