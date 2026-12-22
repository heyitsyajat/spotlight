; Spotlight installer (Inno Setup 6.5). Built by .github/workflows/build.yml after build.cmd.
; Modern dark wizard (own UI): header, step sidebar, options cards, components, installing, finish.
; Per-user install (no administrator). Settings are preserved (%APPDATA%\Shell\ajustes.txt).
; TestMode (ISCC /DTestMode) builds a separate test copy with its own AppId/folder and settings dir.

#ifndef AppVersion
  #define AppVersion "1.1.0"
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
DisableDirPage=yes
DisableReadyPage=yes
WizardStyle=modern dark includetitlebar
WizardSizePercent=100,100
SetupIconFile=spotlight.ico
PrivilegesRequired=lowest
OutputDir=..\dist
#ifdef TestMode
OutputBaseFilename=Spotlight-Test-Setup-{#AppVersion}
#else
OutputBaseFilename=Spotlight-Setup-{#AppVersion}
#endif
Compression=lzma2
SolidCompression=yes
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

[Files]
Source: "..\bin\WacOSShell.exe";   DestDir: "{app}\bin"; Flags: ignoreversion
Source: "..\bin\WacOSSettings.exe"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "..\icones\simbolos\play.fill.svg";    DestDir: "{app}\icones\simbolos"; Flags: ignoreversion
Source: "..\icones\simbolos\pause.fill.svg";   DestDir: "{app}\icones\simbolos"; Flags: ignoreversion
Source: "..\icones\simbolos\forward.fill.svg"; DestDir: "{app}\icones\simbolos"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\THIRD-PARTY-NOTICES.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "installer-logo.bmp"; Flags: dontcopy

[Icons]
Name: "{userprograms}\{#AppName}"; Filename: "{app}\bin\{#AppExe}"
Name: "{userprograms}\{#AppName} Settings"; Filename: "{app}\bin\WacOSSettings.exe"
Name: "{userdesktop}\{#AppName}"; Filename: "{app}\bin\{#AppExe}"; Check: DesktopWanted

[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "{#AppName}"; ValueData: """{app}\bin\{#AppExe}"""; Flags: uninsdeletevalue; Check: StartupWanted

#ifdef TestMode
; Test copy: the test install must never stop the user's real running Spotlight.
#else
[UninstallRun]
Filename: "{app}\bin\{#AppExe}"; Parameters: "--sair"; Flags: runhidden; RunOnceId: "StopSpotlight"
#endif

[Code]
var
  g_installedVersion: string;
  g_custom: Boolean;
  g_desktop: Boolean;
  g_startup: Boolean;
  g_step: Integer;
  g_ready: Boolean;

  Root, Header, HeaderLine, SidePanel, Footer: TPanel;
  PgOptions, PgComponents, PgInstalling, PgFinish: TPanel;
  Logo: TBitmapImage;

  RowP: array[0..3] of TPanel;
  Accent: array[0..3] of TPanel;
  Dot: array[0..3] of TNewStaticText;
  Num: array[0..3] of TNewStaticText;
  StepText: array[0..3] of TNewStaticText;

  NewVerLabel, VerLabel: TNewStaticText;
  CardEOuter, CardEInner, CardCOuter, CardCInner: TPanel;
  RBExpress, RBCustom: TNewRadioButton;
  CBDesktop, CBStartup, FinishCheck: TNewCheckBox;
  ProgressBar: TNewProgressBar;
  PctLabel, StatusLabel, FinishSub: TNewStaticText;
  RemoveLabel, MainLabel, BackLabel: TNewStaticText;
  MainPanel, BackPanel: TPanel;

  OptionsPage, ComponentsPage: TWizardPage;

function C(hex: string): TColor;
begin
  Result := StrToColor(hex);
end;

function MkPanel(Parent: TWinControl; L, T, W, H: Integer; Color: TColor): TPanel;
begin
  Result := TPanel.Create(Parent);
  Result.Parent := Parent;
  Result.Left := ScaleX(L);
  Result.Top := ScaleY(T);
  Result.Width := ScaleX(W);
  Result.Height := ScaleY(H);
  Result.BevelOuter := bvNone;
  Result.BevelInner := bvNone;
  Result.BevelKind := bkNone;
  Result.ParentBackground := False;
  Result.StyleElements := Result.StyleElements - [seClient, seBorder];
  Result.Color := Color;
end;

function MkLabel(Parent: TWinControl; L, T, W, H: Integer; Text: string; Size: Integer;
                  Color: TColor; Bold: Boolean): TNewStaticText;
begin
  Result := TNewStaticText.Create(Parent);
  Result.Parent := Parent;
  Result.AutoSize := False;
  Result.WordWrap := True;
  Result.StyleElements := Result.StyleElements - [seFont];
  Result.Font.Size := Size;
  Result.Font.Color := Color;
  if Bold then Result.Font.Style := [fsBold];
  Result.Left := ScaleX(L);
  Result.Top := ScaleY(T);
  Result.Width := ScaleX(W);
  Result.Height := ScaleY(H);
  Result.Caption := Text;
end;

procedure MakeButton(P: TPanel; Lbl: TNewStaticText; const Text: string; OnClick: TNotifyEvent);
begin
  Lbl.Caption := Text;
  Lbl.OnClick := OnClick;
  P.OnClick := OnClick;
end;

// ---------------- layout ----------------
procedure UpdateMainButton();
begin
  if g_step = 0 then
  begin
    if g_custom then MainLabel.Caption := 'NEXT' else MainLabel.Caption := 'INSTALL';
  end
  else if g_step = 1 then MainLabel.Caption := 'INSTALL'
  else if g_step = 3 then MainLabel.Caption := 'FINISH';
end;

procedure RefreshCards();
begin
  if g_custom then
  begin
    CardEOuter.Color := C('#3B3B42');
    CardCOuter.Color := C('#9BE800');
  end
  else
  begin
    CardEOuter.Color := C('#9BE800');
    CardCOuter.Color := C('#3B3B42');
  end;
  UpdateMainButton();
end;

procedure RefreshSteps();
var
  i: Integer;
  Active: Boolean;
begin
  for i := 0 to 3 do
  begin
    Active := (i = g_step);
    if Active then
    begin
      RowP[i].Color := C('#26262B');
      Accent[i].Visible := True;
      Dot[i].Font.Color := C('#9BE800');
      Num[i].Font.Color := C('#161618');
      StepText[i].Font.Color := C('#FFFFFF');
      StepText[i].Font.Style := [fsBold];
    end
    else
    begin
      RowP[i].Color := C('#19191B');
      Accent[i].Visible := False;
      Dot[i].Font.Color := C('#3A3A42');
      Num[i].Font.Color := C('#A0A0A8');
      StepText[i].Font.Color := C('#8A8A92');
      StepText[i].Font.Style := [];
    end;
  end;
end;

procedure ShowStep(Step: Integer);
begin
  g_step := Step;
  PgOptions.Visible := Step = 0;
  PgComponents.Visible := Step = 1;
  PgInstalling.Visible := Step = 2;
  PgFinish.Visible := Step = 3;
  Footer.Visible := Step <> 2;
  RemoveLabel.Visible := (Step = 0) and (g_installedVersion <> '');
  BackPanel.Visible := Step = 1;
  MainPanel.Visible := (Step = 0) or (Step = 1) or (Step = 3);
  UpdateMainButton();
  RefreshSteps();
end;

// ---------------- navigation ----------------
procedure GoNext();
begin
  WizardForm.NextButton.OnClick(WizardForm.NextButton);
end;

procedure GoBack();
begin
  WizardForm.BackButton.OnClick(WizardForm.BackButton);
end;

procedure MainClick(Sender: TObject);
var
  ErrorCode: Integer;
begin
  if g_step = 3 then
  begin
    if FinishCheck.Checked then
      Exec(ExpandConstant('{app}\bin\{#AppExe}'), '', ExpandConstant('{app}\bin'), SW_SHOWNORMAL,
           ewNoWait, ErrorCode);
    GoNext();
    Exit;
  end;
  if g_step = 0 then
  begin
    if not g_custom then
    begin
      // Express: skip Components
      GoNext();
      Exit;
    end;
  end;
  GoNext();
end;

procedure BackClick(Sender: TObject);
begin
  GoBack();
end;

procedure RemoveClick(Sender: TObject);
var
  s, exe: string;
  rc: Integer;
begin
  if not RegQueryStringValue(HKCU, 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{' + '{#UninstGuid}' + '}_is1',
                             'UninstallString', s) then
    s := ExpandConstant('{app}\unins000.exe');
  if Copy(s, 1, 1) = '"' then
  begin
    Delete(s, 1, 1);
    exe := Copy(s, 1, Pos('"', s) - 1);
  end
  else
    exe := s;
  if MsgBox('Remove {#AppName} from this PC?' + #13#10 +
            'The uninstaller asks later whether to remove your settings.', mbConfirmation, MB_YESNO) = IDYES then
  begin
    if FileExists(exe) then
    begin
      Exec(exe, '', '', SW_SHOWNORMAL, ewNoWait, rc);
      WizardForm.Close();
    end
    else
      MsgBox('The uninstaller was not found.', mbError, MB_OK);
  end;
end;

procedure ExpressClick(Sender: TObject);
begin
  g_custom := False;
  RBExpress.Checked := True;
  RBCustom.Checked := False;
  RefreshCards();
end;

procedure CustomClick(Sender: TObject);
begin
  g_custom := True;
  RBCustom.Checked := True;
  RBExpress.Checked := False;
  RefreshCards();
end;

procedure CompClick(Sender: TObject);
begin
  g_desktop := CBDesktop.Checked;
  g_startup := CBStartup.Checked;
end;

function DesktopWanted(): Boolean;
begin
  Result := g_desktop;
end;

function StartupWanted(): Boolean;
begin
  Result := g_startup;
end;

// ---------------- persistent / custom wizard events ----------------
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

procedure BuildUI();
var
  i, y: Integer;
  P, Inner: TPanel;
  L: TNewStaticText;
begin
  WizardForm.ClientWidth := ScaleX(810);
  WizardForm.ClientHeight := ScaleY(640);
  WizardForm.Color := C('#1E1E1E');
  WizardForm.OuterNotebook.Visible := False;
  WizardForm.PageNameLabel.Visible := False;
  WizardForm.PageDescriptionLabel.Visible := False;
  WizardForm.WizardSmallBitmapImage.Visible := False;
  WizardForm.Bevel.Visible := False;

  Root := MkPanel(WizardForm, 0, 0, 810, 640, C('#1E1E1E'));

  // ---- header
  Header := MkPanel(Root, 0, 0, 810, 56, C('#1E1E1E'));
  ExtractTemporaryFile('installer-logo.bmp');
  Logo := TBitmapImage.Create(Header);
  Logo.Parent := Header;
  Logo.Left := ScaleX(16);
  Logo.Top := ScaleY(8);
  Logo.Width := ScaleX(40);
  Logo.Height := ScaleY(40);
  Logo.Stretch := True;
  Logo.Bitmap.LoadFromFile(ExpandConstant('{tmp}\installer-logo.bmp'));
  MkLabel(Header, 64, 12, 110, 32, 'Spotlight', 15, C('#FFFFFF'), True);
  MkLabel(Header, 162, 18, 90, 24, 'Setup', 11, C('#9A9AA2'), False);
  // language box
  P := MkPanel(Header, 666, 14, 124, 28, C('#3B3B42'));
  Inner := MkPanel(P, 1, 1, 122, 26, C('#26262A'));
  MkLabel(Inner, 12, 5, 82, 18, 'English', 9, C('#E6E6EA'), False);
  MkLabel(Inner, 100, 5, 16, 18, #$25BE, 9, C('#9A9AA2'), False);
  HeaderLine := MkPanel(Root, 0, 56, 810, 2, C('#9BE800'));

  // ---- sidebar
  SidePanel := MkPanel(Root, 0, 58, 214, 582, C('#19191B'));
  for i := 0 to 3 do
  begin
    y := 20 + i * 52;
    RowP[i] := MkPanel(SidePanel, 0, y, 214, 44, C('#19191B'));
    Accent[i] := MkPanel(RowP[i], 0, 0, 3, 44, C('#9BE800'));
    Accent[i].Visible := False;
    Dot[i] := MkLabel(RowP[i], 20, 5, 28, 32, #$25CF, 18, C('#3A3A42'), False);
    Dot[i].Alignment := taCenter;
    Num[i] := MkLabel(RowP[i], 20, 13, 28, 18, IntToStr(i + 1), 9, C('#A0A0A8'), True);
    Num[i].Alignment := taCenter;
    if i = 0 then
      StepText[i] := MkLabel(RowP[i], 56, 12, 150, 22, 'Options', 11, C('#FFFFFF'), True)
    else if i = 1 then
      StepText[i] := MkLabel(RowP[i], 56, 12, 150, 22, 'Components', 11, C('#8A8A92'), False)
    else if i = 2 then
      StepText[i] := MkLabel(RowP[i], 56, 12, 150, 22, 'Installing', 11, C('#8A8A92'), False)
    else
      StepText[i] := MkLabel(RowP[i], 56, 12, 150, 22, 'Finish', 11, C('#8A8A92'), False);
  end;
  NewVerLabel := MkLabel(SidePanel, 20, 508, 180, 20, '', 9, C('#9BE800'), True);
  if g_installedVersion <> '' then
  begin
    VerLabel := MkLabel(SidePanel, 20, 532, 180, 20, 'v' + g_installedVersion, 9, C('#8A8A92'), False);
    if VerCmp(g_installedVersion, '{#AppVersion}') < 0 then
      NewVerLabel.Caption := 'New version v{#AppVersion}'
    else
      NewVerLabel.Caption := 'Installed v{#AppVersion}';
  end
  else
    VerLabel := MkLabel(SidePanel, 20, 532, 180, 20, 'v{#AppVersion}', 9, C('#8A8A92'), False);

  // ---- footer
  Footer := MkPanel(Root, 214, 568, 596, 72, C('#1E1E1E'));
  MkPanel(Footer, 0, 0, 596, 1, C('#2C2C32'));
  RemoveLabel := MkLabel(Footer, 34, 26, 230, 22, 'Remove ' + '{#AppName}', 10, C('#FF6B5E'), False);
  RemoveLabel.OnClick := @RemoveClick;

  BackPanel := MkPanel(Footer, 338, 18, 96, 36, C('#2B2B31'));
  BackLabel := MkLabel(BackPanel, 0, 8, 96, 20, 'BACK', 9, C('#E6E6EA'), True);
  BackLabel.Alignment := taCenter;
  MakeButton(BackPanel, BackLabel, 'BACK', @BackClick);

  MainPanel := MkPanel(Footer, 446, 18, 116, 36, C('#9BE800'));
  MainLabel := MkLabel(MainPanel, 0, 8, 116, 20, 'INSTALL', 10, C('#161618'), True);
  MainLabel.Alignment := taCenter;
  MakeButton(MainPanel, MainLabel, 'INSTALL', @MainClick);

  // ---- Options page
  PgOptions := MkPanel(Root, 214, 58, 596, 510, C('#1E1E1E'));
  MkLabel(PgOptions, 34, 34, 520, 34, 'Installation options', 20, C('#FFFFFF'), True);
  MkLabel(PgOptions, 34, 74, 528, 22, 'Spotlight is ready to install. Choose what to do.', 10, C('#A0A0A8'), False);
  MkLabel(PgOptions, 34, 112, 20, 20, #$2713, 11, C('#9BE800'), True);
  MkLabel(PgOptions, 56, 112, 510, 20, 'Installs for your account only. No administrator rights are needed.', 9, C('#C8C8CE'), False);
  MkLabel(PgOptions, 34, 138, 20, 20, #$2713, 11, C('#9BE800'), True);
  MkLabel(PgOptions, 56, 138, 510, 20, 'Your settings and files stay as they are.', 9, C('#C8C8CE'), False);

  CardEOuter := MkPanel(PgOptions, 34, 178, 528, 98, C('#9BE800'));
  CardEInner := MkPanel(CardEOuter, 2, 2, 524, 94, C('#26262A'));
  CardEInner.OnClick := @ExpressClick;
  RBExpress := TNewRadioButton.Create(CardEInner);
  RBExpress.Parent := CardEInner;
  RBExpress.Left := ScaleX(18);
  RBExpress.Top := ScaleY(14);
  RBExpress.Width := ScaleX(470);
  RBExpress.Height := ScaleY(24);
  RBExpress.Caption := 'Express (recommended)';
  RBExpress.Checked := True;
  RBExpress.StyleElements := RBExpress.StyleElements - [seFont];
  RBExpress.Font.Size := 11;
  RBExpress.Font.Style := [fsBold];
  RBExpress.Font.Color := C('#FFFFFF');
  RBExpress.OnClick := @ExpressClick;
  L := MkLabel(CardEInner, 38, 44, 470, 42,
               'Install Spotlight with all features and the default options. Nothing is removed and your current settings are kept.',
               9, C('#A0A0A8'), False);
  L.OnClick := @ExpressClick;

  CardCOuter := MkPanel(PgOptions, 34, 288, 528, 98, C('#3B3B42'));
  CardCInner := MkPanel(CardCOuter, 2, 2, 524, 94, C('#26262A'));
  CardCInner.OnClick := @CustomClick;
  RBCustom := TNewRadioButton.Create(CardCInner);
  RBCustom.Parent := CardCInner;
  RBCustom.Left := ScaleX(18);
  RBCustom.Top := ScaleY(14);
  RBCustom.Width := ScaleX(470);
  RBCustom.Height := ScaleY(24);
  RBCustom.Caption := 'Custom (advanced)';
  RBCustom.StyleElements := RBCustom.StyleElements - [seFont];
  RBCustom.Font.Size := 11;
  RBCustom.Font.Style := [fsBold];
  RBCustom.Font.Color := C('#FFFFFF');
  RBCustom.OnClick := @CustomClick;
  L := MkLabel(CardCInner, 38, 44, 470, 42,
               'Pick the components yourself, like the desktop shortcut and starting Spotlight when you sign in.',
               9, C('#A0A0A8'), False);
  L.OnClick := @CustomClick;

  // ---- Components page
  PgComponents := MkPanel(Root, 214, 58, 596, 510, C('#1E1E1E'));
  PgComponents.Visible := False;
  MkLabel(PgComponents, 34, 34, 520, 34, 'Components', 20, C('#FFFFFF'), True);
  MkLabel(PgComponents, 34, 74, 528, 22, 'Choose the options you want. You can change them later.', 10, C('#A0A0A8'), False);
  CBDesktop := TNewCheckBox.Create(PgComponents);
  CBDesktop.Parent := PgComponents;
  CBDesktop.Left := ScaleX(34);
  CBDesktop.Top := ScaleY(126);
  CBDesktop.Width := ScaleX(520);
  CBDesktop.Height := ScaleY(24);
  CBDesktop.Caption := 'Create a desktop shortcut';
  CBDesktop.Checked := g_desktop;
  CBDesktop.StyleElements := CBDesktop.StyleElements - [seFont];
  CBDesktop.Font.Size := 10;
  CBDesktop.Font.Color := C('#E6E6EA');
  CBDesktop.OnClick := @CompClick;
  CBStartup := TNewCheckBox.Create(PgComponents);
  CBStartup.Parent := PgComponents;
  CBStartup.Left := ScaleX(34);
  CBStartup.Top := ScaleY(166);
  CBStartup.Width := ScaleX(520);
  CBStartup.Height := ScaleY(24);
  CBStartup.Caption := 'Start Spotlight when I sign in';
  CBStartup.Checked := g_startup;
  CBStartup.StyleElements := CBStartup.StyleElements - [seFont];
  CBStartup.Font.Size := 10;
  CBStartup.Font.Color := C('#E6E6EA');
  CBStartup.OnClick := @CompClick;
  MkLabel(PgComponents, 34, 216, 520, 22, 'The desktop shortcut and the sign-in start can be changed at any time.', 9, C('#8A8A92'), False);

  // ---- Installing page
  PgInstalling := MkPanel(Root, 214, 58, 596, 582, C('#1E1E1E'));
  PgInstalling.Visible := False;
  MkLabel(PgInstalling, 34, 34, 520, 34, 'Installing Spotlight', 20, C('#FFFFFF'), True);
  MkLabel(PgInstalling, 34, 74, 528, 22, 'Please wait while Spotlight is installed on your PC.', 10, C('#A0A0A8'), False);
  ProgressBar := TNewProgressBar.Create(PgInstalling);
  ProgressBar.Parent := PgInstalling;
  ProgressBar.Left := ScaleX(34);
  ProgressBar.Top := ScaleY(136);
  ProgressBar.Width := ScaleX(528);
  ProgressBar.Height := ScaleY(12);
  ProgressBar.Min := 0;
  ProgressBar.Max := 100;
  ProgressBar.Position := 0;
  PctLabel := MkLabel(PgInstalling, 34, 166, 200, 38, '0%', 24, C('#FFFFFF'), True);
  StatusLabel := MkLabel(PgInstalling, 34, 214, 520, 22, 'Preparing the files...', 9, C('#A0A0A8'), False);

  // ---- Finish page
  PgFinish := MkPanel(Root, 214, 58, 596, 510, C('#1E1E1E'));
  PgFinish.Visible := False;
  MkLabel(PgFinish, 34, 34, 520, 34, 'Spotlight is installed', 20, C('#FFFFFF'), True);
  FinishSub := MkLabel(PgFinish, 34, 74, 528, 22, 'Spotlight {#AppVersion} is ready to use.', 10, C('#A0A0A8'), False);
  FinishCheck := TNewCheckBox.Create(PgFinish);
  FinishCheck.Parent := PgFinish;
  FinishCheck.Left := ScaleX(34);
  FinishCheck.Top := ScaleY(132);
  FinishCheck.Width := ScaleX(520);
  FinishCheck.Height := ScaleY(24);
  FinishCheck.Caption := 'Start Spotlight now';
  FinishCheck.Checked := True;
  FinishCheck.StyleElements := FinishCheck.StyleElements - [seFont];
  FinishCheck.Font.Size := 10;
  FinishCheck.Font.Color := C('#E6E6EA');
  MkLabel(PgFinish, 34, 178, 520, 22, 'You can open Spotlight Settings from the Spotlight menu at any time.', 9, C('#8A8A92'), False);

  RefreshCards();
  ShowStep(0);
end;

function InitializeSetup(): Boolean;
var
  v: string;
begin
  Result := True;
  if RegString(HKCU, 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{' + '{#UninstGuid}' + '}_is1', 'DisplayVersion', v) or
     RegString(HKLM, 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{' + '{#UninstGuid}' + '}_is1', 'DisplayVersion', v) then
  begin
    g_installedVersion := v;
    if (v = '{#AppVersion}') and WizardSilent and
       (ExpandConstant('{param:REINSTALL|0}') <> '1') and (ExpandConstant('{param:REPAIR|0}') <> '1') then
    begin
      Log('Spotlight ' + v + ' is already installed. Skipping in silent mode.');
      Result := False;
      Exit;
    end;
  end
  else
    g_installedVersion := '';
end;

procedure InitializeWizard();
begin
  g_custom := False;
  g_desktop := False;
  g_startup := True;
  g_step := 0;
  OptionsPage := CreateCustomPage(wpWelcome, 'Options', '');
  ComponentsPage := CreateCustomPage(OptionsPage.ID, 'Components', '');
  BuildUI();
end;

function ShouldSkipPage(PageID: Integer): Boolean;
begin
  Result := False;
  if (PageID = wpWelcome) or (PageID = wpLicense) or (PageID = wpSelectDir) or (PageID = wpSelectComponents) or
     (PageID = wpSelectProgramGroup) or (PageID = wpSelectTasks) or (PageID = wpReady) or
     (PageID = wpInfoBefore) or (PageID = wpInfoAfter) then
    Result := True
  else if PageID = ComponentsPage.ID then
    Result := not g_custom;
end;

procedure CurPageChanged(CurPageID: Integer);
begin
  if not g_ready then
  begin
    g_ready := True;
  end;
  if CurPageID = OptionsPage.ID then ShowStep(0)
  else if CurPageID = ComponentsPage.ID then ShowStep(1)
  else if CurPageID = wpInstalling then
  begin
    ProgressBar.Position := 0;
    PctLabel.Caption := '0%';
    ShowStep(2);
  end
  else if CurPageID = wpFinished then
  begin
    FinishSub.Caption := 'Spotlight {#AppVersion} is ready to use.';
    ShowStep(3);
  end;
end;

procedure CurInstallProgressChanged(CurProgress, MaxProgress: Integer);
var
  pct: Integer;
begin
  if MaxProgress > 0 then
    pct := (CurProgress * 100) div MaxProgress
  else
    pct := 0;
  if pct < 0 then pct := 0;
  if pct > 100 then pct := 100;
  ProgressBar.Position := pct;
  PctLabel.Caption := IntToStr(pct) + '%';
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  rc: Integer;
  exe: string;
begin
  if CurStep = ssInstall then
  begin
    if StatusLabel <> nil then StatusLabel.Caption := 'Stopping Spotlight and copying files...';
    // An already-running Spotlight would lock the files we replace. Ask it to exit cleanly (--sair).
    exe := ExpandConstant('{app}\bin\{#AppExe}');
    if (ExpandConstant('{#TestGuard}') = '0') and FileExists(exe) then
    begin
      Exec(exe, '--sair', '', SW_HIDE, ewWaitUntilTerminated, rc);
      Sleep(1500);
      // Older shells ignore --sair and keep the .exe locked; force-close them so the new files replace them.
      Exec(ExpandConstant('{sys}\taskkill.exe'), '/F /IM {#AppExe}', '', SW_HIDE, ewWaitUntilTerminated, rc);
      Sleep(500);
    end;
  end
  else if CurStep = ssPostInstall then
  begin
    if StatusLabel <> nil then StatusLabel.Caption := 'Finishing setup...';
  end;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  rm: Boolean;
  dir: string;
begin
  if CurUninstallStep = usUninstall then
  begin
    dir := ExpandConstant('{userappdata}\{#SettingsDirName}');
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
