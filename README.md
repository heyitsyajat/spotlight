<div align="center">

<img src="docs/spotlight-256.png" alt="Spotlight Logo" width="120" height="120">

# Spotlight

**Instant search and a Dynamic Island for Windows 11 — native C++, no Electron.**

[![Build Status](https://github.com/heyitsyajat/spotlight/actions/workflows/build.yml/badge.svg)](https://github.com/heyitsyajat/spotlight/actions/workflows/build.yml)
![Windows 11](https://img.shields.io/badge/Windows-11-0078D4?logo=windows11&logoColor=white)
![C++20](https://img.shields.io/badge/C%2B%2B-20%20Win32-00599C?logo=cplusplus&logoColor=white)
[![Release](https://img.shields.io/github/v/release/heyitsyajat/spotlight?label=release)](https://github.com/heyitsyajat/spotlight/releases)

</div>

Spotlight brings two essential macOS-inspired productivity features natively to Windows 11, built from the ground up in modern C++ with Direct2D and DirectWrite. It runs entirely as a single lightweight background process with **zero external runtime dependencies** (no Electron, no Node.js, no .NET bloat).

- **Spotlight Search** — Press `Alt + Space` anywhere to instantly open a floating, keyboard-driven search box to launch apps, find files, calculate math, and search the web.
- **Dynamic Island** — An elegant interactive status pill at the top of your screen that dynamically adapts to media playback, timers, volume/brightness adjustments, clipboard history, and system notifications.

---

## 📸 Screenshots

<div align="center">

<img src="docs/spotlight/spotlight-search.png" alt="Spotlight Search" width="720">

<sub>**Spotlight Search**: Launch applications, jump to settings, find files, and run instant calculations from a single lightning-fast box.</sub>

<br><br>

<img src="docs/spotlight/island.png" alt="Dynamic Island" width="720">

<sub>**Dynamic Island**: Nestled gracefully at the top of your desktop with real-time glass refraction and smooth scaling animations.</sub>

<br><br>

<table>
<tr>
<td><img src="docs/spotlight/island-music.png" alt="Now Playing" width="360"></td>
<td><img src="docs/spotlight/island-timer.png" alt="Timers" width="360"></td>
</tr>
<tr>
<td align="center"><sub>Now Playing controls with album art and playback state.</sub></td>
<td align="center"><sub>Quick countdown timers, one click away.</sub></td>
</tr>
<tr>
<td><img src="docs/spotlight/island-stats.png" alt="System Statistics" width="360"></td>
<td><img src="docs/spotlight/spotlight-suggestions.png" alt="Web Suggestions" width="360"></td>
</tr>
<tr>
<td align="center"><sub>Live CPU, memory, and network throughput monitoring.</sub></td>
<td align="center"><sub>Instant live web suggestions as you type.</sub></td>
</tr>
</table>

<br>

<img src="docs/spotlight/spotlight-calculator.png" alt="Calculator" width="720">

<sub>**Instant Calculator**: Solve complex mathematical expressions directly inline without opening external apps.</sub>

<br><br>

<img src="docs/spotlight/settings-dashboard.png" alt="Settings Dashboard" width="620">

<sub>**Spotlight Settings**: A unified configuration hub to manage both features, shortcuts, and system integration.</sub>

<br><br>

<table>
<tr>
<td><img src="docs/spotlight/settings-shortcuts.png" alt="Keyboard Shortcuts" width="380"></td>
<td><img src="docs/spotlight/settings-startup.png" alt="Startup Settings" width="380"></td>
</tr>
<tr>
<td align="center"><sub>Customize global keyboard shortcuts.</sub></td>
<td align="center"><sub>Configure silent background startup with Windows.</sub></td>
</tr>
</table>

</div>

> *All screenshots are genuine captures of the application running natively on Windows 11.*

---

## ✨ Features

### 🔍 Spotlight Search
- **Universal Launcher**: Instantly query apps, system control panels, recent files, and web suggestions.
- **Context-Aware**: Closes automatically the moment you switch focus to another window so it never stays in your way.
- **Fully Configurable Shortcut**: Custom modifier matching ensures existing shortcuts (`Alt`, `Ctrl+Shift`, `Win`) in other apps remain completely unaffected.

### 🏝️ Dynamic Island
- **Adaptive Capsule**: Expands smoothly only when active information is presented:
  - **Now Playing**: Track title, artist, and playback controls.
  - **Timers**: Live countdown with interactive pause and reset.
  - **Media HUD**: Clean custom volume and brightness overlays replacing the legacy Windows popup.
  - **Clipboard**: Subtle confirmation badge when copying files or text.
  - **Caps Lock**: Quiet visual status indicator.
  - **System Stats**: Live CPU, RAM, and network meters.
- **Intelligent Occlusion**: Automatically hides itself when any application or game enters exclusive full-screen mode.

### ⚙️ Spotlight Settings
- Independent toggles for Spotlight Search and the Dynamic Island.
- Shortcut remapping with single-click restore to defaults.
- Per-user startup registration (`Run` registry entry).
- Real-time synchronization with flat-file configuration (`%APPDATA%\Shell\ajustes.txt`).

---

## 📦 Installation

1. Head over to the [Releases](https://github.com/heyitsyajat/spotlight/releases) page and download `Spotlight-Setup-x.y.z.exe`.
2. Run the installer. It is per-user and **requires no administrator privileges**.
3. Spotlight registers a Start Menu shortcut and launches immediately in your system tray.

### Unsigned Build Note
The installer is currently **unsigned**. Windows SmartScreen may present a *“Windows protected your PC”* prompt on first launch. Click **More info → Run anyway** to proceed. Every build is produced directly from this source repository by GitHub Actions.

---

## ⌨️ Keyboard Shortcuts

| Shortcut | Action |
|---|---|
| `Alt + Space` | Open Spotlight Search (configurable in Settings) |
| `↑` / `↓` | Navigate search results |
| `Enter` | Launch or open selected result |
| `Esc` | Dismiss Spotlight Search |
| `Ctrl + Alt + Shift + F12` | Emergency quit (if UI is unresponsive) |

---

## 🛠️ System Requirements

| Component | Minimum Specification |
|---|---|
| **OS** | Windows 11 (64-bit) |
| **Runtime** | None (Statically linked native binaries) |
| **Storage** | ~6 MB disk space |
| **Display** | Any resolution; multi-monitor aware |

---

## 🏗️ Building from Source

### Prerequisites
- Windows 11 (64-bit)
- **Visual Studio 2022** (or MSVC Build Tools) with the **Desktop development with C++** workload.

### Build Commands
Run the following from a standard Command Prompt (`cmd`):

```bat
build.cmd            :: Build everything (shell + settings)
build.cmd shell      :: Build bin\WacOSShell.exe only
build.cmd ajustes    :: Build bin\WacOSSettings.exe only
```

Binaries output to `bin\`. To build the standalone Inno Setup installer locally, install [Inno Setup 6](https://jrsoftware.org/isinfo.php) and execute:

```bat
ISCC.exe installer\spotlight.iss
```

---

## 🤝 Contributing

Contributions, bug reports, and feature requests are welcome! Please read [CONTRIBUTING.md](CONTRIBUTING.md) before submitting pull requests.

---

## 📄 License & Attribution

Spotlight is derived from [WacOS](https://github.com/renzyxx/WacOS) by renzyxx, and is published with explicit permission. 

The original **WacOS Source-Available License** governs the source code and build artifacts in [LICENSE](LICENSE). Please review [NOTICE.md](NOTICE.md) for full derivative attribution and [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md) for third-party licenses.

*Apple, macOS, SF Symbols, and related product names are trademarks and copyrights of Apple Inc. No Apple proprietary assets are distributed with this repository.*
