; LNvox - AGPL-3.0-only
; ISCC /DVersion=0.5.0 /DArtefacts=<dossier LNvox_artefacts\Release> packaging\windows\LNvox.iss
#ifndef Version
  #error Version manquante
#endif
#ifndef Artefacts
  #error Artefacts manquant
#endif

[Setup]
; Ne jamais changer cet identifiant : il relie les mises a jour et la desinstallation.
AppId={{0FA9DDC2-6B63-4344-AFC6-28D4CB228314}
AppName=LNvox
AppVersion={#Version}
AppPublisher=Lnkhey
DefaultDirName={autopf}\LNvox
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableWelcomePage=yes
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=commandline
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
; Le DAW n'est jamais ferme d'office : on demande de le faire (voir [Code]).
CloseApplications=no
WizardStyle=modern dark
SetupIconFile=LNvox.ico
UninstallDisplayIcon={app}\LNvox.ico
OutputBaseFilename=LNvox-{#Version}-Windows
Compression=lzma2/max
SolidCompression=yes

[Types]
Name: "full"; Description: "Everything"
Name: "custom"; Description: "Choose"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plugin (most DAWs)"; Types: full custom
Name: "clap"; Description: "CLAP plugin (Bitwig Studio, REAPER)"; Types: full custom
Name: "app"; Description: "Standalone app (no DAW needed)"; Types: full custom

; Une version copiee a la main a deja cree ces dossiers : sans cela, la desinstallation les laisserait vides.
[Dirs]
Name: "{autocf64}\VST3\LNvox.vst3"; Components: vst3; Flags: uninsalwaysuninstall
Name: "{autocf64}\VST3\LNvox.vst3\Contents"; Components: vst3; Flags: uninsalwaysuninstall
Name: "{autocf64}\VST3\LNvox.vst3\Contents\Resources"; Components: vst3; Flags: uninsalwaysuninstall
Name: "{autocf64}\VST3\LNvox.vst3\Contents\x86_64-win"; Components: vst3; Flags: uninsalwaysuninstall

[Files]
Source: "{#Artefacts}\VST3\LNvox.vst3\*"; DestDir: "{autocf64}\VST3\LNvox.vst3"; Components: vst3; Flags: recursesubdirs ignoreversion
Source: "{#Artefacts}\CLAP\LNvox.clap"; DestDir: "{autocf64}\CLAP"; Components: clap; Flags: ignoreversion
Source: "{#Artefacts}\Standalone\LNvox.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion
Source: "LNvox.ico"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion
Source: "..\..\THIRD-PARTY-NOTICES.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\LNvox"; Filename: "{app}\LNvox.exe"; Components: app

[Code]
function InUse(const Path: String): Boolean;
var
  Stream: TFileStream;
begin
  Result := False;
  if not FileExists(Path) then Exit;
  try
    Stream := TFileStream.Create(Path, fmOpenReadWrite or fmShareExclusive);
    Stream.Free;
  except
    Result := True;
  end;
end;

function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;
  if CurPageID <> wpReady then Exit;
  if InUse(ExpandConstant('{autocf64}\VST3\LNvox.vst3\Contents\x86_64-win\LNvox.vst3'))
     or InUse(ExpandConstant('{autocf64}\CLAP\LNvox.clap')) or InUse(ExpandConstant('{app}\LNvox.exe')) then
  begin
    SuppressibleMsgBox('LNvox is open. Save your work, close your DAW, then click Install again.', mbInformation, MB_OK, IDOK);
    Result := False;
  end;
end;
