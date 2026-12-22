# Spotlight Project Status

## Recent Work: Interactive Installer Redesign (v1.1.0)

### What was investigated
- Current installer: Inno Setup 6 (`installer/spotlight.iss`), v1.0.0
- The "weird menu" was a custom 3-option chooser ("Repair/Reinstall/Uninstall") that appeared when an existing install was detected
- Build pipeline: MSVC C++ (build.cmd) → bin/WacOSShell.exe → ISCC → dist/Spotlight-Setup.exe
- Local IS6 installed at `C:\Users\yajat\AppData\Local\Programs\Inno Setup 6\ISCC.exe`

### What was changed
- **Version bump**: 1.0.0 → 1.1.0
- **Removed** the custom 3-option chooser (the "weird menu")
- **Added** a simple `MsgBox` before the wizard when an existing install is detected, showing:
  - "Spotlight 1.1.0 is detected. A newer version will replace it." (if older installed)
  - "Spotlight 1.1.0 is detected. It will be reinstalled." (if same version)
- **Preserved**:
  - All wizard flow (Welcome → License → Directory → Tasks → Install → Done)
  - Settings preservation (personal files never modified by installer)
  - Uninstall prompt to keep/remove personal settings
  - TestMode (`/DTestMode`) for isolated builds
  - All file associations, shortcuts, startup task, uninstall registry entries

### Files modified
- `installer/spotlight.iss` — cleaned up [Code] section, removed ModePage/chooser logic, added ShowInstallStatus() helper

### Build artifacts
- `dist/Spotlight-Setup-1.1.0.exe` — main installer (3.3 MB)
- `dist/Spotlight-Test-Setup-1.1.0.exe` — test installer (950 KB, isolated AppId)

### Tests performed
- Compiled with local ISCC (Inno Setup 6) ✓
- Both regular and TestMode versions built successfully ✓
- No runtime execution yet (would need user confirmation to prevent affecting live install)

### Known problems
- None identified in the build process
- Old `dist/Spotlight-Setup-1.0.0.exe` removed to avoid confusion

### Recommended next steps
1. Test the installer locally by running `Spotlight-Test-Setup-1.1.0.exe` (installs to a separate AppData folder, won't affect your live Spotlight)
2. Replace the current release with 1.1.0 on GitHub (update tag or create new release)
3. Verify the CI workflow will produce the same output (GitHub Actions environment has IS6)

---

*Status document maintained per user's "Long-Term Memory Management" preference: project decisions and outcomes should be recorded here.*