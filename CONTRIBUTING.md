# Contributing to Spotlight

Thank you for your interest in contributing to Spotlight! Spotlight is a high-performance, native Windows 11 productivity utility written in C++ (Win32 + Direct2D). 

To keep the application fast, lightweight, and reliable, please review these guidelines before opening a pull request.

---

## 🧭 Project Architecture

Spotlight keeps its scope strictly focused on two core features:

| Directory | What it contains |
|---|---|
| `src/shell/` | The background process (`WacOSShell.exe`): Spotlight Search, Dynamic Island, tray integration, global hotkey listener, and system observers. |
| `src/ajustes/` | Spotlight Settings (`WacOSSettings.exe`): The graphical configuration dashboard that writes user preferences. |
| `src/comum/` | Shared headers: settings schema file I/O, shortcut capture, Direct2D drawing helpers, and internationalization strings. |
| `src/menu/` | Shared custom context menu used across both the shell and settings window. |
| `src/finder/` | Direct2D drawing primitives (`gfx`, `shadow`, `textfield`, `tahoe`) reused by Settings. |
| `installer/` | Inno Setup 6 configuration script (`spotlight.iss`) for building the installer. |
| `docs/spotlight/` | Official screenshots used in documentation. |

> *Note: Please do not submit PRs adding upstream WacOS applications such as the desktop dock, menu bar, or window decoration modules. Spotlight intentionally ships only Spotlight Search and the Dynamic Island.*

---

## 💻 Development Environment Setup

- **Operating System**: Windows 11 (64-bit)
- **Compiler**: Visual Studio 2022 (or MSVC Build Tools) with the **Desktop development with C++** workload.
- **Dependencies**: None. No package managers, submodules, or external runtimes are required.

---

## 🔨 Build & Run Instructions

Open a standard Command Prompt (`cmd`) at the repository root:

```bat
build.cmd              :: Build everything (shell + settings)
build.cmd shell      :: Build bin\WacOSShell.exe only
build.cmd ajustes    :: Build bin\WacOSSettings.exe only
```

To test your changes:
1. Run `bin\WacOSShell.exe`.
2. Press `Alt + Space` to open search.
3. If an older background instance is already running, quit it first using `Ctrl + Alt + Shift + F12` (the Windows linker cannot overwrite a locked running executable).

---

## 🌿 Branch & Commit Conventions

- **Branch Naming**: Create feature or fix branches prefixed appropriately:
  - `fix/shortcut-conflict`
  - `feat/island-timer`
  - `docs/update-readme`
- **Commit Messages**: Keep subject lines imperative, present-tense, and under 72 characters:
  ```text
  Hide the island while a borderless fullscreen window is in front
  ```
- Explain *why* a change was made in the commit body when the reasoning is not immediately obvious from the diff.

---

## 🔀 Pull Request Process

1. **Test Locally**: Build the project with `build.cmd` and verify that the features affected by your change work correctly.
2. **Open PR**: Provide a clear description outlining what changed, why, and how you verified it.
3. **CI Validation**: Ensure GitHub Actions builds successfully on the Windows CI runner.
4. **Iterate**: Address reviewer feedback with clean additional commits rather than destructive force-pushes.

---

## 📜 Quality Standards

- **Coding Style**: Match the surrounding codebase (4-space indentation, `L"…"` wide strings, zero exceptions in UI code).
- **Zero New Dependencies**: Maintain the requirement that the project builds using the MSVC toolchain alone.
- **Event-Driven**: Do not add continuous background polling loops to solve timing issues; rely on existing Win32 event hooks and timers.
- **Localization**: Any user-visible text must be added to the translation tables (`src/comum/idioma_*.inc`) with a proper English fallback.
- **No Artifacts**: Never commit compiled binaries (`bin/`, `*.obj`), build logs, personal configuration paths, or credentials.
