; Frostbyte вЂ” СѓСЃС‚Р°РЅРѕРІС‰РёРє Inno Setup 6
; РЎРѕР±РёСЂР°РµС‚СЃСЏ РєРѕРјР°РЅРґРѕР№: ISCC.exe installer\frostbyte.iss
; Р РµР·СѓР»СЊС‚Р°С‚: dist\Frostbyte-Setup-1.0.exe

#define MyAppName "Frostbyte"
#define MyAppVersion "1.0"
#define MyAppPublisher "Frostbyte"
#define MyAppExeName "Frostbyte.exe"
#define BuildDir "..\build"

[Setup]
AppId={{7C4E1A52-9F0B-4E1D-9C6A-3B2F5D8E1A44}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
PrivilegesRequired=admin
OutputDir=..\dist
OutputBaseFilename=Frostbyte-Setup-{#MyAppVersion}
SetupIconFile=app.ico
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
WizardImageFile=wizard.bmp
WizardSmallImageFile=wizard-small.bmp
WizardImageStretch=no
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
UninstallDisplayIcon={app}\{#MyAppExeName}
CloseApplications=yes
RestartApplications=no
AllowNoIcons=yes
VersionInfoVersion=1.0.0.0
VersionInfoCompany={#MyAppPublisher}
VersionInfoDescription=РЈСЃС‚Р°РЅРѕРІС‰РёРє Frostbyte
VersionInfoProductName={#MyAppName}

[Languages]
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"

[Tasks]
Name: "desktopicon"; Description: "РЎРѕР·РґР°С‚СЊ СЏСЂР»С‹Рє РЅР° СЂР°Р±РѕС‡РµРј СЃС‚РѕР»Рµ"; GroupDescription: "Р”РѕРїРѕР»РЅРёС‚РµР»СЊРЅРѕ:"

[Files]
; РЎР°РјРѕ РїСЂРёР»РѕР¶РµРЅРёРµ Рё РґРІРёР¶РєРё
Source: "{#BuildDir}\Frostbyte.exe";        DestDir: "{app}"; Flags: ignoreversion
Source: "{#BuildDir}\watchdogfrostbyte.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#BuildDir}\frostbyte_engine.dll"; DestDir: "{app}"; Flags: ignoreversion

; Р‘РёР±Р»РёРѕС‚РµРєРё Qt
Source: "{#BuildDir}\Qt6*.dll"; DestDir: "{app}"; Flags: ignoreversion

; РџР»Р°РіРёРЅС‹ Qt
Source: "{#BuildDir}\platforms\*";          DestDir: "{app}\platforms";          Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#BuildDir}\styles\*";             DestDir: "{app}\styles";             Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#BuildDir}\imageformats\*";       DestDir: "{app}\imageformats";       Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#BuildDir}\iconengines\*";        DestDir: "{app}\iconengines";        Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#BuildDir}\tls\*";                DestDir: "{app}\tls";                Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#BuildDir}\networkinformation\*"; DestDir: "{app}\networkinformation"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#BuildDir}\generic\*";            DestDir: "{app}\generic";            Flags: ignoreversion recursesubdirs createallsubdirs

; Р”РѕРєСѓРјРµРЅС‚Р°С†РёСЏ
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion skipifsourcedoesntexist

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"
Name: "{group}\РЈРґР°Р»РёС‚СЊ {#MyAppName}"; Filename: "{uninstallexe}"
Name: "{userdesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "Р—Р°РїСѓСЃС‚РёС‚СЊ {#MyAppName}"; Flags: nowait postinstall skipifsilent

[UninstallRun]
; Р“Р°СЃРёРј РїСЂРѕС†РµСЃСЃС‹ Рё СѓР±РёСЂР°РµРј Р·Р°РґР°С‡Сѓ СЃС‚РѕСЂРѕР¶Р°, С‡С‚РѕР±С‹ РЅРµ РѕСЃС‚Р°Р»РѕСЃСЊ С…РІРѕСЃС‚РѕРІ
Filename: "{sys}\taskkill.exe"; Parameters: "/F /IM Frostbyte.exe /T";        Flags: runhidden; RunOnceId: "KillApp"
Filename: "{sys}\taskkill.exe"; Parameters: "/F /IM watchdogfrostbyte.exe /T"; Flags: runhidden; RunOnceId: "KillWatchdog"
Filename: "{sys}\schtasks.exe"; Parameters: "/Delete /TN FrostbyteWatchdog /F"; Flags: runhidden; RunOnceId: "DelTask"

[UninstallDelete]
; РљРѕРїРёРё РґРІРёР¶РєРѕРІ СЃРѕР·РґР°СЋС‚СЃСЏ РїСЂРё РїРµСЂРІРѕРј Р·Р°РїСѓСЃРєРµ, РёС… СѓСЃС‚Р°РЅРѕРІС‰РёРє РЅРµ СЃС‚Р°РІРёР»
Type: filesandordirs; Name: "{app}\engines"
; РџСЂР°РІРёР»Р° Рё Р»РѕРі СЃС‚РѕСЂРѕР¶Р° Р¶РёРІСѓС‚ РІ ProgramData
Type: filesandordirs; Name: "{commonappdata}\Frostbyte"

[Code]
function InitializeSetup(): Boolean;
var
  ResultCode: Integer;
begin
  // Р•СЃР»Рё Frostbyte СѓР¶Рµ РѕС‚РєСЂС‹С‚ вЂ” Р·Р°РєСЂС‹РІР°РµРј, РёРЅР°С‡Рµ С„Р°Р№Р»С‹ Р±СѓРґСѓС‚ Р·Р°РЅСЏС‚С‹.
  Exec(ExpandConstant('{sys}\taskkill.exe'), '/F /IM Frostbyte.exe /T', '',
       SW_HIDE, ewWaitUntilTerminated, ResultCode);
  Result := True;
end;
