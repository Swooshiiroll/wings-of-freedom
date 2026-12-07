; Wings of Freedom Launcher: the Windows setup (design/launcher.md, Installers). Inno Setup 6.
; tools/dev.sh build compiles it from the staged launcher:
;
;   ISCC /DAppVersion=1.0.0 /DStageDir=<staged launcher folder> /O<output folder> launcher.iss
;
; and, when a certificate is given (WOF_SIGN_PFX), /DSign with a "wofsign" sign tool, so the
; setup and its uninstaller are signed too.
;
; It asks: install for me only (no admin prompt, %LOCALAPPDATA%\Programs) or for all users
; (Program Files, admin prompt). It writes installed.txt beside the launcher saying which, so the
; launcher's own update installs the same way (/CURRENTUSER or /ALLUSERS, silently, then
; /RELAUNCH starts it again).

#ifndef AppVersion
  #error Give /DAppVersion=X.Y.Z (LAUNCHER_VERSION)
#endif
#ifndef StageDir
  #error Give /DStageDir=<the staged launcher folder>
#endif

#define AppName "Wings of Freedom Launcher"
#define AppExe "WingsOfFreedomLauncher.exe"

[Setup]
; Never change the AppId: it is how Windows knows an update from a second install.
AppId={{9C35CD02-FC36-4078-9CC4-188D1E6E0890}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=Anode Softworks
AppPublisherURL=https://github.com/Swooshiiroll/wings-of-freedom
AppSupportURL=https://github.com/Swooshiiroll/wings-of-freedom/issues
VersionInfoVersion={#AppVersion}
VersionInfoCompany=Anode Softworks
VersionInfoDescription={#AppName} Setup
DefaultDirName={autopf}\{#AppName}
DisableProgramGroupPage=yes
DisableDirPage=auto
; Just me needs no admin; all users asks for it (the dialog, or /CURRENTUSER and /ALLUSERS).
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog commandline
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputBaseFilename=wings-of-freedom-launcher-{#AppVersion}-setup
SetupIconFile=..\..\assets\icon\wings-of-freedom.ico
UninstallDisplayIcon={app}\{#AppExe}
UninstallDisplayName={#AppName}
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
; The launcher closes itself before its update installs; anything else holding its files is
; closed, and not restarted (the update's /RELAUNCH does that).
CloseApplications=yes
RestartApplications=no
#ifdef Sign
SignTool=wofsign
SignedUninstaller=yes
#endif

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#StageDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{app}\{#AppExe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent
; The launcher's own update: started again as the user (not as admin) once it's installed.
Filename: "{app}\{#AppExe}"; Flags: nowait runasoriginaluser; Check: Relaunching

[UninstallDelete]
Type: files; Name: "{app}\installed.txt"

[Code]
// /RELAUNCH on the command line: the launcher's own update, which starts it again at the end.
function Relaunching: Boolean;
var
  I: Integer;
begin
  Result := False;
  for I := 1 to ParamCount do
    if CompareText(ParamStr(I), '/RELAUNCH') = 0 then
      Result := True;
end;

// installed.txt: how it was installed, for the launcher's own update (core/self_update.hpp).
procedure CurStepChanged(CurStep: TSetupStep);
var
  Mode: String;
begin
  if CurStep = ssPostInstall then
  begin
    if IsAdminInstallMode then
      Mode := 'all'
    else
      Mode := 'user';
    SaveStringToFile(ExpandConstant('{app}\installed.txt'),
      '# Written by the setup: how the launcher was installed (all users or just one).' + #13#10 +
      'mode = ' + Mode + #13#10, False);
  end;
end;

// Uninstalling asks whether the game directory goes too: the installed versions of the game
// and the saves. The default is to keep it. It can only be the uninstalling user's.
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  Dir: String;
begin
  if CurUninstallStep = usPostUninstall then
  begin
    Dir := ExpandConstant('{userappdata}\Wings of Freedom');
    if DirExists(Dir) and not UninstallSilent then
      if MsgBox('Also delete the game directory?' + #13#10 + #13#10 + Dir + #13#10 + #13#10 +
                'It holds the installed versions of the game and your saves. ' +
                'Keep it to install the launcher again later and carry on.',
                mbConfirmation, MB_YESNO or MB_DEFBUTTON2) = IDYES then
        DelTree(Dir, True, True, True);
  end;
end;
