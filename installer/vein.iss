; 盘脉 · Vein — Inno Setup installer script
; Build: ISCC.exe installer\vein.iss   (override version: /DMyAppVersion=0.1.0)

#define MyAppName "盘脉 Vein"
#define MyAppPublisher "TryWorld2026"
#define MyAppURL "https://github.com/TryWorld2026/vein"
#define MyAppExeName "vein.exe"

#ifndef MyAppVersion
  #define MyAppVersion "0.1.10"
#endif

[Setup]
; Stable application identity for upgrades/uninstall.
AppId={{8B3E6F0A-2C4D-4E7A-9B1F-5D6C8E2A4F71}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}/issues
AppUpdatesURL={#MyAppURL}/releases
VersionInfoVersion={#MyAppVersion}.0
VersionInfoProductVersion={#MyAppVersion}
VersionInfoProductName={#MyAppName}
VersionInfoDescription={#MyAppName} - Windows 磁盘空间可视化与清理
VersionInfoCompany={#MyAppPublisher}
DefaultDirName={autopf}\Vein
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog commandline
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
OutputDir=..\dist
OutputBaseFilename=Vein-Setup-{#MyAppVersion}
Compression=lzma2/max
SolidCompression=yes
; Match the app's warm near-black surface, bone type and crimson liquid mark.
WizardStyle=modern dark includetitlebar hidebevels
WizardBackColor=#0b0809
WizardBackImageFile=assets\back.png
WizardImageFile=assets\wizard.png
WizardImageBackColor=#0b0809
WizardSmallImageFile=assets\small.png
WizardSmallImageBackColor=none
SetupIconFile=assets\vein.ico
DisableWelcomePage=no
DisableReadyPage=yes
CloseApplications=yes
RestartApplications=no
UninstallDisplayName={#MyAppName}
UninstallDisplayIcon={app}\vein.ico
ShowLanguageDialog=auto

[Languages]
Name: "chinesesimplified"; MessagesFile: "ChineseSimplified.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "..\vein.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "assets\vein.ico"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\README.zh-CN.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\THIRD_PARTY_NOTICES.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\CODE_SIGNING.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; IconFilename: "{app}\vein.ico"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; IconFilename: "{app}\vein.ico"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#MyAppName}}"; Flags: nowait postinstall skipifsilent
