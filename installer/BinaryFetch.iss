#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif

[Setup]
; Replace with the AppId from your v1.8 script so upgrades replace old installs
AppId={{FDAC5501-FEBA-43AA-AD17-8AE82AE0D9E4}
AppName=BinaryFetch
AppVersion={#AppVersion}
DefaultDirName={autopf}\BinaryFetch
DefaultGroupName=BinaryFetch
DisableProgramGroupPage=yes
LicenseFile=..\Icon & License\license.txt
SetupIconFile=..\Icon & License\BinaryFetch.ico
UninstallDisplayIcon={app}\BinaryFetch.exe
OutputDir=..\dist
OutputBaseFilename=BinaryFetch-Setup-{#AppVersion}
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
ChangesEnvironment=yes
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Tasks]
Name: "addpath"; Description: "Add BinaryFetch to PATH (run it from any terminal)"

[Files]
Source: "..\build\bin\Release\BinaryFetch.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\Icon & License\license.txt"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion

[Icons]
Name: "{group}\Uninstall BinaryFetch"; Filename: "{uninstallexe}"

[Code]
const EnvKey = 'SYSTEM\CurrentControlSet\Control\Session Manager\Environment';

procedure SetInPath(Add: Boolean);
var
  Paths, Dir: string;
  P: Integer;
begin
  if not RegQueryStringValue(HKLM, EnvKey, 'Path', Paths) then exit;
  Dir := ExpandConstant('{app}');
  P := Pos(';' + Uppercase(Dir) + ';', ';' + Uppercase(Paths) + ';');
  if Add and (P = 0) then
  begin
    if (Paths <> '') and (Paths[Length(Paths)] <> ';') then Paths := Paths + ';';
    Paths := Paths + Dir;
  end
  else if (not Add) and (P > 0) then
  begin
    Delete(Paths, P, Length(Dir) + 1);
  end
  else
    exit;
  RegWriteExpandStringValue(HKLM, EnvKey, 'Path', Paths);
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if (CurStep = ssPostInstall) and WizardIsTaskSelected('addpath') then SetInPath(True);
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usUninstall then SetInPath(False);
end;
