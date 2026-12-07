# Contributing to Spotlight

Thanks for taking the time to help. Spotlight is a small, native Windows application written in C++
(Win32 + Direct2D), so the workflow is deliberately short: build, run, test, open a pull request.

## Project overview

| Path | What it is |
|---|---|
| `src/shell/` | The background process: Spotlight Search, Dynamic Island, tray integration, hotkey |
| `src/ajustes/` | Spotlight Settings (the only UI that writes user settings) |
| `src/comum/` | Shared headers: settings file, shortcuts, drawing helpers, translations |
| `src/menu/` | The shared context menu used by the shell and the settings window |
| `src/finder/` | Only the drawing primitives (`gfx`, `shadow`, `textfield`, `tahoe`) reused by Settings |
| `installer/` | Inno Setup definition used by CI to build the installer |
| `docs/spotlight/` | Product screenshots |

The project intentionally contains only the two features it ships. Please do not add the upstream
WacOS applications, dock, menu bar or window-decoration modules back to this repository.

## Development environment

- Windows 11 (64-bit)
- Visual Studio 2022, or the Build Tools, with **Desktop development with C++**
- No package manager, no submodules, no runtime to install

## Build and run

```bat
build.cmd              :: everything
build.cmd shell        :: only bin\WacOSShell.exe
build.cmd ajustes      :: only bin\WacOSSettings.exe
```

Run `bin\WacOSShell.exe` and press `Alt + Space`. If an older instance is running, quit it first
(`Ctrl + Alt + Shift + F12`) — the linker cannot replace a running executable.

## Branch and commit conventions

- Branch from `main`: `fix/shortcut-conflict`, `feat/island-timer`, `docs/install-notes`.
- One logical change per commit. Present tense, imperative subject, ≤ 72 characters:

  ```text
  Hide the island while a borderless fullscreen window is in front
  ```

- Explain *why* in the body when the reason is not obvious from the diff.
- Never force-push a branch other people may have checked out.

## Reporting bugs

Include:

- Windows version and build (`winver`), display scaling and number of monitors;
- what you did, what you expected, what happened;
- `bin\shell.log` if the shell is involved (it is rewritten on every launch);
- the relevant lines of `%APPDATA%\Shell\ajustes.txt`.

Please check whether the bug also happens with the other feature turned off in Settings; that single
data point usually identifies which subsystem is responsible.

## Feature requests

Describe the problem, not only the solution, and say how the feature fits Spotlight Search or the
Dynamic Island. Changes to window management, taskbar behaviour or fullscreen handling need a
reproduction before they are accepted — those areas are shared with every other application on the
desktop.

## Pull request process

1. Build locally and run the scenarios your change touches.
2. Fill in a short description: what changed, why, how you tested it.
3. Keep the diff focused. Refactors unrelated to the change belong in their own PR.
4. CI must be green (it builds the app and the installer on a Windows runner).
5. A maintainer reviews; address comments with new commits rather than force-pushes.

## Quality expectations

- Match the style of the surrounding code: 4-space indent, `L"…"` wide strings, no exceptions in UI code.
- No new dependencies. The application must stay buildable with the MSVC toolchain alone.
- Do not add background polling loops to fix timing problems; use the existing event/timer hooks.
- Any user-visible string goes through the translation table (`src/comum/idioma_*.inc`) with an
  English fallback.
- Never commit build output (`bin/`, `*.obj`, logs), personal paths or credentials.

## Testing

Minimum before a PR:

- the app builds with `build.cmd`;
- Spotlight opens with `Alt + Space`, finds and launches an application, closes with `Esc`;
- the Dynamic Island shows, hides and does not cover fullscreen applications;
- Settings opens, changes the shortcut, and the change takes effect without restarting.

State in the PR which of these you actually ran. “Not tested” is acceptable; claiming a test that was
not performed is not.

## License and attribution

By contributing you agree that your contribution is licensed under the same terms as the project
(see [LICENSE](LICENSE)). Keep the original WacOS copyright notices and the attribution in
[NOTICE.md](NOTICE.md) intact; do not relicense the project or any part of it.
