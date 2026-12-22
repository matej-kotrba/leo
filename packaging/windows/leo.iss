#ifndef LeoVersion
; x-release-please-start-version
#define LeoVersion "0.1.1"
; x-release-please-end
#endif
[Setup]
AppId=cz.mako.leo
AppName=leo
AppVersion={#LeoVersion}
#ifdef LeoArch
ArchitecturesAllowed={#LeoArch}
#endif
DefaultDirName={localappdata}\Programs\leo
PrivilegesRequired=lowest
WizardStyle=modern
SetupIconFile=..\..\assets\seal.ico
DisableDirPage=no
ChangesEnvironment=yes
OutputBaseFilename=leo-Setup
UninstallDisplayIcon={app}\leo.exe
[Tasks]
Name: "desktop"; Description: "Create a desktop shortcut"; GroupDescription: "A Start menu shortcut is included. Optional shortcuts:"; Flags: unchecked
Name: "login"; Description: "Start leo when I sign in to Windows"; Flags: unchecked
Name: "path"; Description: "Add leo to my PATH for command-line use"; GroupDescription: "Advanced:"; Flags: unchecked
[Files]
Source: "leo.exe"; DestDir: "{app}"
Source: "ThirdPartyNotices.txt"; DestDir: "{app}"; Flags: skipifsourcedoesntexist
[Icons]
Name: "{userprograms}\leo"; Filename: "{app}\leo.exe"
Name: "{userdesktop}\leo"; Filename: "{app}\leo.exe"; Tasks: desktop
Name: "{userstartup}\leo"; Filename: "{app}\leo.exe"; Tasks: login
[Run]
Filename: "{app}\leo.exe"; Description: "Launch leo"; Flags: nowait postinstall skipifsilent
[Code]
procedure CurStepChanged(Step: TSetupStep);
var P,D: String;
begin
 if (Step=ssPostInstall) and WizardIsTaskSelected('path') then begin
 D:=ExpandConstant('{app}');
 RegQueryStringValue(HKCU,'Environment','Path',P);
 if Pos(';'+Lowercase(D)+';', ';'+Lowercase(P)+';')=0 then begin
 if P<>'' then P:=P+';';
 if RegWriteExpandStringValue(HKCU,'Environment','Path',P+D) then
 RegWriteStringValue(HKCU,'Software\leo','AddedPath',D);
 end;
 end;
end;
procedure CurUninstallStepChanged(Step: TUninstallStep);
var P,D: String; I: Integer;
begin
 if (Step=usUninstall) and RegQueryStringValue(HKCU,'Software\leo','AddedPath',D) and RegQueryStringValue(HKCU,'Environment','Path',P) then begin
 P:=';'+P+';';
 I:=Pos(';'+D+';',P);
 if I>0 then begin
 Delete(P,I,Length(D)+1);
 RegWriteExpandStringValue(HKCU,'Environment','Path',Copy(P,2,Length(P)-2));
 end;
 RegDeleteValue(HKCU,'Software\leo','AddedPath');
 end;
end;
