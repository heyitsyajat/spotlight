<div align="center">

<img src="docs/spotlight-256.png" alt="Spotlight" width="120" height="120">

# Spotlight

**Instant search and a Dynamic Island for Windows 11 — native C++, no Electron.**

[![Build](https://github.com/heyitsyajat/spotlight/actions/workflows/build.yml/badge.svg)](https://github.com/heyitsyajat/spotlight/actions/workflows/build.yml)
![Windows 11](https://img.shields.io/badge/Windows-11-0078D4?logo=windows11&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-Win32%20%2B%20Direct2D-00599C?logo=cplusplus&logoColor=white)
[![Release](https://img.shields.io/github/v/release/heyitsyajat/spotlight?label=release)](https://github.com/heyitsyajat/spotlight/releases)

</div>

Spotlight is two things working together, both living in one small background process:

- **Spotlight Search** — press `Alt + Space` anywhere and a search window opens in the middle of the
  screen. Type to find and launch applications, jump to files, and run everyday actions.
- **Dynamic Island** — a pill at the top of the screen that shows what is happening right now: the
  current track, timers, volume and brightness changes, copied items and alerts.

Everything is drawn with Direct2D and DirectWrite, sits outside the normal window layout, and stays
out of the way of fullscreen apps. Nothing is bundled: no browser engine, no web views, no runtime.

## Screenshots

<div align="center">

<img src="docs/spotlight/spotlight-search.png" alt="Spotlight Search" width="720">

<sub>Spotlight Search: applications, settings panes, recent files and web suggestions, all from one box.</sub>

<br><br>

<img src="docs/spotlight/island.png" alt="Dynamic Island" width="720">

<sub>The Dynamic Island above the desktop, with its glass refraction.</sub>

<br><br>

<table>
<tr>
<td><img src="docs/spotlight/island-music.png" alt="Now playing" width="360"></td>
<td><img src="docs/spotlight/island-timer.png" alt="Timers" width="360"></td>
</tr>
<tr>
<td align="center"><sub>Now playing, with transport controls.</sub></td>
<td align="center"><sub>Timers, one click away.</sub></td>
</tr>
<tr>
<td><img src="docs/spotlight/island-stats.png" alt="Statistics" width="360"></td>
<td><img src="docs/spotlight/spotlight-suggestions.png" alt="Web suggestions" width="360"></td>
</tr>
<tr>
<td align="center"><sub>Live CPU, memory and network.</sub></td>
<td align="center"><sub>Web suggestions while you type.</sub></td>
</tr>
</table>

<br>

<img src="docs/spotlight/spotlight-calculator.png" alt="Spotlight Search calculator" width="720">

<sub>Built-in calculator, inline in the results.</sub>

<br><br>

<img src="docs/spotlight/settings-dashboard.png" alt="Spotlight Settings dashboard" width="620">

<sub>Spotlight Settings — one place for both features, the shortcut and startup.</sub>

<br><br>

<table>
<tr>
<td><img src="docs/spotlight/settings-shortcuts.png" alt="Keyboard shortcut settings" width="380"></td>
<td><img src="docs/spotlight/settings-startup.png" alt="Startup settings" width="380"></td>
</tr>
<tr>
<td align="center"><sub>Choose the search shortcut.</sub></td>
<td align="center"><sub>Start with Windows, in the background.</sub></td>
</tr>
</table>

</div>

> All screenshots are genuine captures of the application running on Windows 11.

## Features

### Spotlight Search

`Alt + Space` opens the search window wherever you are. Results are grouped and keyboard-driven: type
to filter, use the arrow keys to move, `Enter` to open, `Esc` to close. Applications are launched, files
are opened with their default program, and built-in actions run directly from the list.

- Opens in the middle of the screen and takes input immediately.
- Closes as soon as you switch to another window, so it never sits in the way.
- The shortcut is configurable; the modifier keys are matched exactly, so `Alt`, `Ctrl+Shift` and
  `Win` shortcuts in other apps keep working.

### Dynamic Island

A compact pill at the top of the screen that expands only when it has something to say:

- **Now playing** — track, artist and playback state.
- **Timers** — countdown with pause and reset.
- **Volume and brightness** — a native HUD instead of the Windows popup.
- **Clipboard** — a short confirmation when files are copied.
- **Alerts** — notifications that fit the pill instead of a corner toast.
- **Caps Lock** — a quiet indicator.
- **Statistics** — live CPU, memory and network throughput.

The island is an always-on-top overlay: it does not reserve desktop space, does not move other
windows and hides itself while a fullscreen app or game is in the foreground.

### Spotlight Settings

`Spotlight Settings` (installed next to the app) controls both features independently:

- Turn Spotlight Search and the Dynamic Island on or off separately.
- Change the search shortcut and restore the default.
- Enable or disable starting with Windows (a per-user `Run` entry).
- Appearance, language and feature options.
- Open the settings file and folder directly.

<p align="center">
  <img src="docs/spotlight/settings-features.png" alt="Spotlight Settings features" width="620">
</p>

## Installation

1. Open [Releases](https://github.com/heyitsyajat/spotlight/releases) and download the latest
   `Spotlight-Setup-x.y.z.exe`.
2. Run it. The installer is per-user — **no administrator rights are required**.
3. Spotlight starts with a Start Menu shortcut, and optionally at sign-in.

The installer is built by GitHub Actions from a tag; see [`.github/workflows/build.yml`](.github/workflows/build.yml).

### Unsigned build

The installer is **not code-signed**. Windows SmartScreen may show *“Windows protected your PC”* the
first time; choose **More info → Run anyway**. The source of every build is this repository, and the
artifact is produced by the workflow linked above.

### Uninstall

*Settings → Apps → Installed apps → Spotlight → Uninstall*, or *Add or remove programs*. Your settings
in `%APPDATA%\Shell` are left in place; delete that folder to remove them too.

## System requirements

| | |
|---|---|
| OS | Windows 11 (64-bit) |
| Runtime | None — the binaries are native and statically linked to the MSVC runtime |
| Disk | ~6 MB |
| Display | Any; the island centres itself on the primary monitor |

## Keyboard shortcuts

| Shortcut | Action |
|---|---|
| `Alt + Space` | Open Spotlight Search (configurable in Settings) |
| `↑` / `↓` | Move through results |
| `Enter` | Open the selected result |
| `Esc` | Close Spotlight Search |
| `Ctrl + Alt + Shift + F12` | Quit Spotlight (fallback if the UI is unresponsive) |

## Configuration

Settings are stored as plain text in `%APPDATA%\Shell\ajustes.txt`. The Settings app and the shell
read and write the same file, so changes made by one are picked up by the other. The file is created
on first run with defaults.

Useful keys:

| Key | Meaning |
|---|---|
| `ilha` | Dynamic Island on (`1`) or off (`0`) |
| `spotlight_ativo` | Spotlight Search on (`1`) or off (`0`) |
| `atalho_spotlight` | Modifier for the search shortcut (`alt`, `ctrl`, …) |
| `ilha_estilo` | Island shape |

## Build

Requirements: Windows 11 and **Visual Studio 2022** (or the Build Tools) with the *Desktop development
with C++* workload. No other dependency.

```bat
build.cmd            :: shell + settings
build.cmd shell      :: bin\WacOSShell.exe only
build.cmd ajustes    :: bin\WacOSSettings.exe only
```

The executables land in `bin\`. To reproduce the release installer locally you need
[Inno Setup 6](https://jrsoftware.org/isinfo.php); CI does this automatically:

```bat
ISCC.exe installer\spotlight.iss
```

Binary file names use the internal `WacOS` prefix (`WacOSShell.exe`, `WacOSSettings.exe`); the
user-facing name everywhere — Task Manager description, shortcuts, installer — is Spotlight.

## Contributing

Bug reports, feature requests and pull requests are welcome. Please read
[CONTRIBUTING.md](CONTRIBUTING.md) first.

## License and attribution

Spotlight is derived from [WacOS](https://github.com/renzyxx/WacOS) by renzyxx, and is published
with the author's permission. The original **WacOS Source-Available License** is kept unchanged in
[LICENSE](LICENSE): the source is published so it can be read, audited and built, but it is **not**
open source and it may not be redistributed or reused in other projects. See
[NOTICE.md](NOTICE.md) for the derivative-work statement and [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md)
for third-party material.

macOS, SF Symbols and the Apple icons are trademarks and copyrights of Apple Inc. No Apple assets are
distributed with this project.

## Known limitations

- The installer is unsigned (see above).
- The in-app *Software Update* page is not wired to this repository yet; updates are published on the
  [Releases](https://github.com/heyitsyajat/spotlight/releases) page.
- Spotlight intentionally ships only search and the Dynamic Island: the dock, menu bar, Finder and the
  other applications of the upstream project are not part of this build.
