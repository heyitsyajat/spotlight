@echo off
rem Spotlight (Spotlight Search + Dynamic Island for Windows 11) - native C++ Win32 + Direct2D.
rem   build.cmd            builds everything (shell and settings)
rem   build.cmd shell      just bin\WacOSShell.exe (Spotlight Search + Dynamic Island)
rem   build.cmd ajustes    just bin\WacOSSettings.exe (Spotlight Settings)
rem Needs Visual Studio 2022 with the C++ tools (or the Build Tools). No other dependency.
setlocal
set "VSDIR=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools"
if not exist "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not exist "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" (echo Visual Studio 2022 with C++ not found. & exit /b 1)
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist bin\obj mkdir bin\obj
if not exist bin\obj\comum mkdir bin\obj\comum

rem version label (bin\versao.txt: latest release, commit, date); a failure here does not stop the build
powershell -NoProfile -ExecutionPolicy Bypass -File tools\versao.ps1 >nul 2>nul

rem icons and VERSIONINFO for the three programs
set "RES=bin\obj\res"
powershell -NoProfile -ExecutionPolicy Bypass -File tools\recursos.ps1 -Out %RES% >nul || exit /b 1
for %%n in (WacOSShell WacOSSettings) do (
  rc /nologo /fo %RES%\%%n.res %RES%\%%n.rc >nul || exit /b 1
)

set CFLAGS=/nologo /EHsc /O2 /W3 /std:c++20 /utf-8 /DUNICODE /D_UNICODE /Fo:bin\obj\
set LIBS=user32.lib gdi32.lib ole32.lib oleaut32.lib shell32.lib shlwapi.lib d2d1.lib dwrite.lib dwmapi.lib shcore.lib uuid.lib advapi32.lib
set LFLAGS=/link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED %LIBS%

rem right-click menu shared by the shell and the settings
cl %CFLAGS% /c src\menu\context_menu.cpp || exit /b 1
cl %CFLAGS% /c src\comum\ajustes_schema.cpp /Fo:bin\obj\comum\ajustes_schema.obj || exit /b 1

if /i "%1"=="shell" goto shell
if /i "%1"=="ajustes" goto ajustes

call :shell || exit /b 1
call :ajustes || exit /b 1
exit /b 0

:shell
rem /PDBALTPATH: the exe stores only the PDB name (the full path carries the Windows account name)
cl %CFLAGS% /Zi /Fd:bin\obj\shell.pdb src\shell\*.cpp bin\obj\context_menu.obj bin\obj\comum\ajustes_schema.obj %RES%\WacOSShell.res /Fe:bin\WacOSShell.exe %LFLAGS% version.lib wlanapi.lib powrprof.lib propsys.lib windowscodecs.lib d3d11.lib dxgi.lib dcomp.lib dxguid.lib /DEBUG /OPT:REF /OPT:ICF /PDB:bin\obj\WacOSShell.pdb /PDBALTPATH:%%_PDB%% || exit /b 1
if /i "%1"=="shell" exit /b 0
exit /b 0

:ajustes
cl %CFLAGS% src\ajustes\*.cpp src\finder\gfx.cpp src\finder\shadow.cpp src\finder\textfield.cpp src\finder\tahoe.cpp bin\obj\context_menu.obj bin\obj\comum\ajustes_schema.obj %RES%\WacOSSettings.res /Fe:bin\WacOSSettings.exe %LFLAGS% d3d11.lib dxgi.lib dcomp.lib windowscodecs.lib || exit /b 1
exit /b 0
