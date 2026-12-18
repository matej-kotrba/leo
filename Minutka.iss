[Setup]
AppId=cz.mako.minutka
AppName=Minutka
AppVersion=0.1
DefaultDirName={localappdata}\Programs\Minutka
PrivilegesRequired=lowest
ChangesEnvironment=yes
OutputBaseFilename=Minutka-Setup
UninstallDisplayIcon={app}\minutka.exe
[Tasks]
Name: "desktop"; Description: "Vytvořit zástupce na ploše"; Flags: unchecked
Name: "path"; Description: "Přidat do uživatelské PATH"; Flags: unchecked
Name: "login"; Description: "Spustit při přihlášení"; Flags: unchecked
[Files]
Source: "minutka.exe"; DestDir: "{app}"
[Icons]
Name: "{userprograms}\Minutka"; Filename: "{app}\minutka.exe"
Name: "{userdesktop}\Minutka"; Filename: "{app}\minutka.exe"; Tasks: desktop
Name: "{userstartup}\Minutka"; Filename: "{app}\minutka.exe"; Tasks: login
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
 RegWriteStringValue(HKCU,'Software\Minutka','AddedPath',D);
 end;
 end;
end;
procedure CurUninstallStepChanged(Step: TUninstallStep);
var P,D: String; I: Integer;
begin
 if (Step=usUninstall) and RegQueryStringValue(HKCU,'Software\Minutka','AddedPath',D) and RegQueryStringValue(HKCU,'Environment','Path',P) then begin
 P:=';'+P+';';
 I:=Pos(';'+D+';',P);
 if I>0 then begin
 Delete(P,I,Length(D)+1);
 RegWriteExpandStringValue(HKCU,'Environment','Path',Copy(P,2,Length(P)-2));
 end;
 RegDeleteValue(HKCU,'Software\Minutka','AddedPath');
 end;
end;
