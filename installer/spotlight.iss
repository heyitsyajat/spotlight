; Spotlight installer (Inno Setup 6). Built by .github/workflows/build.yml after build.cmd.
; Per-user install (no administrator). Interactive wizard with:
;   - fresh install (directory, Start Menu + optional Desktop shortcut, startup enabled by default)
;   - detection of an existing installation: Update when older, explanation when already current
;   - Repair (restores missing/damaged files; personal settings are never touched)
;   - Uninstall (asks whether to keep personal settings)
; Personal settings live in %APPDATA%\Shell\ajustes.txt and are never written by this installer.
; TestMode (ISCC /DTestMode) builds a separate test copy with its own AppId, folder and settings dir.

#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif

#ifdef TestMode
  #define AppId "{{7A1C9D2E-1234-4F3A-9A2C-1C0D5A7B4E99}"
  #define UninstGuid "7A1C9D2E-1234-4F3A-9A2C-1C0D5A7B4E99"
  #define AppName "Spotlight Test"
  #define DefaultDir "{localappdata}\Programs\Spotlight Test"
  #define SettingsDirName "ShellTest"
  #define TestGuard "1"
#else
  #define AppId "{{6F0B4E6A-6F5B-4F3A-9A2C-1C0D5A7B4E10}"
  #define UninstGuid "6F0B4E6A-6F5B-4F3A-9A2C-1C0D5A7B4E10"
  #define AppName "Spotlight"
  #define DefaultDir "{localappdata}\Programs\Spotlight"
  #define SettingsDirName "Shell"
  #define TestGuard "0"
#endif

#define AppPublisher "Spotlight"
#define AppExe "WacOSShell.exe"

[Setup]
AppId={#AppId}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={#DefaultDir}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
OutputDir=..\dist
#ifdef TestMode
OutputBaseFilename=Spotlight-Test-Setup-{#AppVersion}
#else
OutputBaseFilename=Spotlight-Setup-{#AppVersion}
#endif
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
WizardImageFile=wizard-image.bmp
WizardSmallImageFile=wizard-small.bmp
SetupIconFile=spotlight.ico
UninstallDisplayName={#AppName}
UninstallDisplayIcon={app}\bin\{#AppExe}
LicenseFile=..\LICENSE
CloseApplications=force
RestartApplications=no
VersionInfoVersion={#AppVersion}.0
VersionInfoProductName={#AppName}
VersionInfoCompany={#AppPublisher}
VersionInfoDescription={#AppName} Setup

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "startup"; Description: "Start {#AppName} when I sign in"; GroupDescription: "Startup:"

[Files]
Source: "..\bin\WacOSShell.exe";   DestDir: "{app}\bin"; Flags: ignoreversion
Source: "..\bin\WacOSSettings.exe"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "..\icones\simbolos\play.fill.svg";    DestDir: "{app}\icones\simbolos"; Flags: ignoreversion
Source: "..\icones\simbolos\pause.fill.svg";   DestDir: "{app}\icones\simbolos"; Flags: ignoreversion
Source: "..\icones\simbolos\forward.fill.svg"; DestDir: "{app}\icones\simbolos"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\THIRD-PARTY-NOTICES.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{userprograms}\{#AppName}"; Filename: "{app}\bin\{#AppExe}"
Name: "{userprograms}\{#AppName} Settings"; Filename: "{app}\bin\WacOSSettings.exe"
Name: "{userdesktop}\{#AppName}"; Filename: "{app}\bin\{#AppExe}"; Tasks: desktopicon

[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "{#AppName}"; ValueData: """{app}\bin\{#AppExe}"""; Flags: uninsdeletevalue; Tasks: startup

[Run]
Filename: "{app}\bin\{#AppExe}"; Description: "Start {#AppName}"; Flags: nowait postinstall skipifsilent

#ifdef TestMode
; Test copy: the test install must never stop the user's real running Spotlight.
#else
[UninstallRun]
Filename: "{app}\bin\{#AppExe}"; Parameters: "--sair"; Flags: runhidden; RunOnceId: "StopSpotlight"
#endif

[Code]
var
  ModePage: TInputOptionWizardPage;
  g_mode: string;              // fresh, update, same
  g_installedVersion: string;
  g_installedDir: string;
  g_uninstaller: string;

function VerPart(s: string; idx: Integer): Integer;
var
  i, cur: Integer;
begin
  cur := 0; Result := 0;
  for i := 1 to Length(s) do
  begin
    if s[i] = '.' then
    begin
      if cur = idx then Exit;
      Inc(cur);
    end
    else if (s[i] >= '0') and (s[i] <= '9') then
    begin
      if cur = idx then Result := Result * 10 + (Ord(s[i]) - Ord('0'));
    end;
  end;
end;

// >0 when a is newer than b, <0 when older, 0 when equal
function VerCmp(a, b: string): Integer;
var
  i, pa, pb: Integer;
begin
  Result := 0;
  for i := 0 to 3 do
  begin
    pa := VerPart(a, i); pb := VerPart(b, i);
    if pa <> pb then begin if pa > pb then Result := 1 else Result := -1; Exit; end;
  end;
end;

function UninstKey(): string;
begin
  Result := 'Software\Microsoft\Windows\CurrentVersion\Uninstall\' + '{' + '{#UninstGuid}' + '}' + '_is1';
end;

function SettingsDir(): string;
begin
  Result := ExpandConstant('{userappdata}\{#SettingsDirName}');
end;

function RegString(Hive: Integer; const Key, Value: string; var OutStr: string): Boolean;
var
  s: string;
begin
  if RegQueryStringValue(Hive, Key, Value, s) and (s <> '') then
  begin
    OutStr := s; Result := True;
  end
  else Result := False;
end;

procedure DetectInstall();
var
  key, v, d, u: string;
begin
  key := UninstKey();
  g_installedVersion := ''; g_installedDir := ''; g_uninstaller := '';
  if not RegString(HKCU, key, 'DisplayVersion', v) then
    RegString(HKLM, key, 'DisplayVersion', v);
  if v <> '' then
  begin
    g_installedVersion := v;
    if not RegString(HKCU, key, 'InstallLocation', d) then
      RegString(HKLM, key, 'InstallLocation', d);
    g_installedDir := d;
    if not RegString(HKCU, key, 'UninstallString', u) then
      RegString(HKLM, key, 'UninstallString', u);
    g_uninstaller := u;
    // UninstallString may be quoted
    if (Length(g_uninstaller) > 1) and (g_uninstaller[1] = '"') then
      g_uninstaller := Copy(g_uninstaller, 2, Length(g_uninstaller) - 2);
    if (g_uninstaller = '') and (g_installedDir <> '') then
      g_uninstaller := AddBackslash(g_installedDir) + 'unins000.exe';
    if g_installedDir = '' then g_installedDir := ExpandConstant('{app}');
    if VerCmp(g_installedVersion, '{#AppVersion}') < 0 then g_mode := 'update'
    else g_mode := 'same';
  end
  else
    g_mode := 'fresh';
  Log('Spotlight setup: installed version [' + g_installedVersion + '], mode [' + g_mode + ']');
end;

function GetUninstaller(): string;
begin
  Result := g_uninstaller;
  if (Result = '') or not FileExists(Result) then
    Result := AddBackslash(g_installedDir) + 'unins000.exe';
end;

function InitializeSetup(): Boolean;
begin
  DetectInstall();
  Result := True;
  // Silent run over the same version: do not reinstall unless asked (/REPAIR=1 or /REINSTALL=1)
  if WizardSilent and (g_mode = 'same') then
  begin
    if (ExpandConstant('{param:REPAIR|0}') <> '1') and (ExpandConstant('{param:REINSTALL|0}') <> '1') then
    begin
      Log('Spotlight ' + g_installedVersion + ' is already installed. Nothing to do.');
      Result := False;
    end;
  end;
end;

procedure InitializeWizard();
var
  sub: string;
begin
  if g_mode = 'fresh' then Exit;
  if g_mode = 'update' then
    sub := 'Spotlight ' + g_installedVersion + ' is installed. This installer has version {#AppVersion}.'
  else
    sub := 'Spotlight ' + g_installedVersion + ' is already installed and up to date. No update is needed.';
  ModePage := CreateInputOptionPage(wpWelcome,
    'Spotlight is already installed',
    'Choose what to do with the existing installation',
    sub, True, False);
  if g_mode = 'update' then
  begin
    ModePage.Add('Update to version {#AppVersion} (keeps your settings and shortcuts)');
    ModePage.Add('Repair the existing installation (restores missing or damaged files)');
    ModePage.Add('Uninstall Spotlight');
    ModePage.SelectedValueIndex := 0;
  end
  else
  begin
    ModePage.Add('Repair the installation (restores missing or damaged files)');
    ModePage.Add('Reinstall version {#AppVersion}');
    ModePage.Add('Uninstall Spotlight');
    ModePage.SelectedValueIndex := 0;
  end;
end;

function ShouldSkipPage(PageID: Integer): Boolean;
begin
  Result := False;
  if (g_mode = 'fresh') and Assigned(ModePage) and (PageID = ModePage.ID) then Result := True;
  if WizardSilent and Assigned(ModePage) and (PageID = ModePage.ID) then Result := True;
end;

procedure RunUninstallerAndExit();
var
  unins: string;
  rc: Integer;
begin
  unins := GetUninstaller();
  if FileExists(unins) then
  begin
    Exec(unins, '', '', SW_SHOW, ewWaitUntilTerminated, rc);
  end
  else
    MsgBox('The uninstaller was not found. Remove {#AppName} from Settings > Apps.', mbError, MB_OK);
  Abort;
end;

function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;
  if Assigned(ModePage) and (CurPageID = ModePage.ID) then
  begin
    if ModePage.SelectedValueIndex = 2 then
      RunUninstallerAndExit();
  end;
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  rc: Integer;
  exe: string;
begin
  if CurStep = ssInstall then
  begin
    // An already-running Spotlight would lock the files we replace. Ask it to exit cleanly (--sair).
    exe := ExpandConstant('{app}\bin\{#AppExe}');
    if (ExpandConstant('{#TestGuard}') = '0') and FileExists(exe) then
    begin
      Exec(exe, '--sair', '', SW_HIDE, ewWaitUntilTerminated, rc);
      Sleep(1500);
      // Versões antigas do Shell não entendem --sair e continuavam segurando o .exe; sem isso o instalador não
      // conseguia substituir o WacOSShell.exe (ficava o antigo) e só trocava o WacOSSettings.exe.
      Exec(ExpandConstant('{sys}\taskkill.exe'), '/F /IM {#AppExe}', '', SW_HIDE, ewWaitUntilTerminated, rc);
      Sleep(500);
    end;
  end;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  rm: Boolean;
  dir: string;
begin
  if CurUninstallStep = usUninstall then
  begin
    dir := SettingsDir();
    if UninstallSilent then
      rm := ExpandConstant('{param:REMOVESETTINGS|0}') = '1'
    else
      rm := MsgBox('Do you also want to remove your personal {#AppName} settings?' + #13#10 +
                   'Choose No to keep them for a future install (recommended).',
                   mbConfirmation, MB_YESNO or MB_DEFBUTTON2) = IDYES;
    if rm then
      DelTree(dir, True, True, True);
  end;
end;
