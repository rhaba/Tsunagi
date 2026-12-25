; Tsunagi's installer, made with Inno Setup 6 (free: jrsoftware.org). One setup exe with the whole package in it:
;
;   iscc installer\vanacore.iss /DVersion=0.9.9 [/DSource=<package folder>] [/DApp=<folder with TsunagiApp.exe/.dll>]
;
; Source defaults to build\package\Tsunagi (build-release.bat's); App to app\build\Release, used when the package hasn't
; TsunagiApp itself (tools\release.ps1 puts it in). The setup lands in build\installer.
;
; Per user, no administrator rights: Tsunagi writes its settings and logs beside itself, so it goes in the player's own
; folder: Tsunagi beside FINAL FANTASY XI (the registry's install, one folder up: ...\SquareEnix\Tsunagi) when the player
; can write there, else %LOCALAPPDATA%\Programs\Tsunagi; never Program Files (a folder the player can't write to is turned
; down). Installing over an install updates it, in its folder: the player's scripts\boot.txt, vanacore.ini, profiles,
; config\ and logs\ are never touched, and uninstalling leaves them too.
;
; Dark, on the App's backdrop (background.png: app\res\themes\1.jpg past its border lines, darkened), the logo in the corner.

#ifndef Version
  #define Version "0.0.0"
#endif
#ifndef Source
  #define Source "..\build\package\Tsunagi"
#endif
#ifndef App
  #define App "..\app\build\Release"
#endif

[Setup]
; Tsunagi's own: with Tsunagi's the setup would take a Tsunagi install for an older Tsunagi, and replace it
AppId={{70DA631F-1376-4AD4-9144-0277B273580C}
AppName=Tsunagi
AppVersion={#Version}
AppVerName=Tsunagi {#Version}
AppPublisher=Spongeh
AppPublisherURL=https://github.com/rhaba/Tsunagi
DefaultDirName={code:DefaultDir}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
OutputDir=..\build\installer
OutputBaseFilename=TsunagiInstaller
SetupIconFile=..\app\res\VanaCore.ico
UninstallDisplayIcon={app}\TsunagiApp.exe
UninstallDisplayName=Tsunagi
WizardStyle=modern dark hidebevels
WizardBackImageFile=background.png
WizardBackColor=#0B1220
WizardSmallImageFile=logo.png
WizardImageFile=wizard.png
Compression=lzma2/ultra64
SolidCompression=yes
ArchitecturesAllowed=x86compatible
MinVersion=6.1sp1
#ifdef Sign
; the setup and the uninstaller it puts in signed by /Sazure=<command> (no release does yet: Tsunagi has no certificate)
SignTool=azure
SignedUninstaller=yes
#endif

[Tasks]
Name: desktopicon; Description: "Desktop shortcut"

[Files]
; the package, less the player's own boot.txt and the debug map
Source: "{#Source}\*"; DestDir: "{app}"; Excludes: "\scripts\boot.txt,*.map,*.pdb"; Flags: recursesubdirs createallsubdirs ignoreversion
; the default boot.txt, only when there's none (it's the player's from then on, and stays when Tsunagi's uninstalled)
Source: "{#Source}\scripts\boot.txt"; DestDir: "{app}\scripts"; Flags: onlyifdoesntexist uninsneveruninstall
#if !FileExists(AddBackslash(Source) + "TsunagiApp.exe")
Source: "{#App}\TsunagiApp.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#App}\TsunagiApp.dll"; DestDir: "{app}"; Flags: ignoreversion
#endif

[Icons]
Name: "{autoprograms}\Tsunagi"; Filename: "{app}\TsunagiApp.exe"; WorkingDir: "{app}"; Comment: "Start FINAL FANTASY XI with Tsunagi"
Name: "{autodesktop}\Tsunagi"; Filename: "{app}\TsunagiApp.exe"; WorkingDir: "{app}"; Comment: "Start FINAL FANTASY XI with Tsunagi"; Tasks: desktopicon; Check: NoDesktopShortcut

[Run]
Filename: "{app}\TsunagiApp.exe"; Description: "Open Tsunagi"; Flags: nowait postinstall skipifsilent

[Messages]
SetupWindowTitle=Install Tsunagi
FinishedHeadingLabel=Tsunagi is installed!
FinishedLabel=Thank you for installing Tsunagi by Spongeh! It is based on VanaCore by Vekien & Carver; for help with Tsunagi, ask Spongeh (github.com/rhaba/Tsunagi), not VanaCore's makers. Once in game, type /vana to get started!
FinishedLabelNoIcons=Thank you for installing Tsunagi by Spongeh! It is based on VanaCore by Vekien & Carver; for help with Tsunagi, ask Spongeh (github.com/rhaba/Tsunagi), not VanaCore's makers. Once in game, type /vana to get started!
; the folder page: one line by the folder, the box under it
SelectDirLabel3=Tsunagi will be installed in this folder. Click Next to go on, or Browse to pick another.
SelectDirBrowseLabel=

[Code]
// every page's heading is Tsunagi's name and version, no line under it; the folder box up where the line it no longer has was
procedure InitializeWizard;
var
  Lift: Integer;
begin
  Lift := WizardForm.DirEdit.Top - WizardForm.SelectDirBrowseLabel.Top;
  WizardForm.SelectDirBrowseLabel.Visible := False;
  WizardForm.DirEdit.Top := WizardForm.DirEdit.Top - Lift;
  WizardForm.DirBrowseButton.Top := WizardForm.DirBrowseButton.Top - Lift;
end;

procedure CurPageChanged(CurPageID: Integer);
begin
  WizardForm.PageNameLabel.Caption := 'TSUNAGI v{#Version}';
  WizardForm.PageDescriptionLabel.Caption := '';
end;

// FINAL FANTASY XI's folder as PlayOnline installed it (32-bit registry; US, EU, then JP), '' when it isn't there
function FfxiFolder: String;
var
  Keys: array[0..2] of String;
  I: Integer;
begin
  Result := '';
  Keys[0] := 'PlayOnlineUS'; Keys[1] := 'PlayOnlineEU'; Keys[2] := 'PlayOnline';
  for I := 0 to 2 do
    if RegQueryStringValue(HKLM32, 'SOFTWARE\' + Keys[I] + '\InstallFolder', '0001', Result) and (Result <> '') then begin
      Result := RemoveBackslashUnlessRoot(Result);
      if DirExists(Result) then Exit;
    end;
  Result := '';
end;

// whether the player can write in Dir. One that isn't there yet is tried with a folder of its own, made in the nearest folder
// above it that's there: in C:\ Windows lets the player make folders, though not files (Program Files, Windows: neither)
function Writable(Dir: String): Boolean;
var
  Above, Made, Probe: String;
begin
  Dir := RemoveBackslashUnlessRoot(Dir);
  Above := Dir;
  while (Above <> '') and not DirExists(Above) and (ExtractFileDir(Above) <> Above) do
    Above := ExtractFileDir(Above);
  Result := DirExists(Above);
  if not Result then Exit;
  Made := '';
  if Above <> Dir then begin
    Made := AddBackslash(Above) + 'tsunagi-setup.tmp';
    Result := CreateDir(Made);
    if not Result then Exit;
    Above := Made;
  end;
  Probe := AddBackslash(Above) + 'vanacore-setup.tmp';
  Result := SaveStringToFile(Probe, '', False);
  if Result then DeleteFile(Probe);
  if Made <> '' then RemoveDir(Made);
end;

// The desktop shortcut made only when there isn't one to this install already: made again (each update the App runs), Windows
// moves it from where the player put it
function NoDesktopShortcut: Boolean;
var
  Path: String;
  Shell, Link: Variant;
begin
  Path := ExpandConstant('{autodesktop}\Tsunagi.lnk');
  Result := True;
  if not FileExists(Path) then Exit;
  try
    Shell := CreateOleObject('WScript.Shell');
    Link := Shell.CreateShortcut(Path);
    Result := CompareText(Link.TargetPath, ExpandConstant('{app}\TsunagiApp.exe')) <> 0;
  except
    Result := False; // (it couldn't be read: left as it is)
  end;
end;

// Tsunagi beside FINAL FANTASY XI (SquareEnix\Tsunagi) when it can go there, else the player's own Programs
function DefaultDir(Param: String): String;
var
  Ffxi: String;
begin
  Ffxi := FfxiFolder;
  if (Ffxi <> '') and (ExtractFileDir(Ffxi) <> Ffxi) and Writable(ExtractFileDir(Ffxi)) then
    Result := AddBackslash(ExtractFileDir(Ffxi)) + 'Tsunagi'
  else
    Result := ExpandConstant('{autopf}\Tsunagi');
end;

// Tsunagi keeps its settings and logs beside itself: a folder the player can't write to won't do
function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;
  if (CurPageID = wpSelectDir) and not Writable(WizardDirValue) then begin
    MsgBox('Tsunagi can''t be installed in ' + WizardDirValue + ': Windows only lets administrators change that folder, and ' +
           'Tsunagi keeps its settings and logs beside itself. Pick a folder outside Program Files.', mbError, MB_OK);
    Result := False;
  end;
end;
