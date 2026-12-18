; Spotlight installer (Inno Setup 6). Built by .github/workflows/build.yml after build.cmd.
; Per-user install (no administrator), Start Menu shortcuts, normal uninstall from Apps & features.

#define AppName "Spotlight"
#define AppVersion "1.0.0"
#define AppPublisher "Spotlight"
#define AppExe "WacOSShell.exe"

[Setup]
AppId={{6F0B4E6A-6F5B-4F3A-9A2C-1C0D5A7B4E10}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={localappdata}\Programs\Spotlight
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
OutputDir=..\dist
OutputBaseFilename=Spotlight-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName={#AppName}
UninstallDisplayIcon={app}\bin\{#AppExe}
LicenseFile=..\LICENSE
CloseApplications=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "startup"; Description: "Start {#AppName} when I sign in"; GroupDescription: "Startup:"; Flags: unchecked

[Files]
Source: "..\bin\WacOSShell.exe";   DestDir: "{app}\bin"; Flags: ignoreversion
Source: "..\icones\simbolos\play.fill.svg";    DestDir: "{app}\icones\simbolos"; Flags: ignoreversion
Source: "..\icones\simbolos\pause.fill.svg";   DestDir: "{app}\icones\simbolos"; Flags: ignoreversion
Source: "..\icones\simbolos\forward.fill.svg"; DestDir: "{app}\icones\simbolos"; Flags: ignoreversion
Source: "..\bin\WacOSSettings.exe"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\THIRD-PARTY-NOTICES.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{userprograms}\{#AppName}"; Filename: "{app}\bin\{#AppExe}"
Name: "{userprograms}\{#AppName} Settings"; Filename: "{app}\bin\WacOSSettings.exe"

[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "{#AppName}"; ValueData: """{app}\bin\{#AppExe}"""; Flags: uninsdeletevalue; Tasks: startup

[Run]
Filename: "{app}\bin\{#AppExe}"; Description: "Start {#AppName}"; Flags: nowait postinstall skipifsilent

[UninstallRun]
Filename: "{app}\bin\{#AppExe}"; Parameters: "--sair"; Flags: runhidden; RunOnceId: "StopSpotlight"
