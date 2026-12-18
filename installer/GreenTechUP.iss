#ifndef AppVersion
  #define AppVersion "0.7.0"
#endif

#define AppName "GreenTechUP"
#define AppPublisher "TechNoLimitDEV"

[Setup]
AppId={{6B92F38E-CC93-4F82-A51C-5B13D4E2C101}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
AppPublisherURL=https://github.com/TechNoLimitDEV/GreenTechUP
AppSupportURL=https://github.com/TechNoLimitDEV/GreenTechUP/issues
AppUpdatesURL=https://github.com/TechNoLimitDEV/GreenTechUP/releases
DefaultDirName={autopf}\GreenTechUP
DefaultGroupName=GreenTechUP
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
OutputDir=..\artifacts
OutputBaseFilename=GreenTechUP-Setup-{#AppVersion}-windows-x64
UninstallDisplayIcon={app}\GreenTechUP.exe
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
CloseApplications=yes
RestartApplications=no
VersionInfoVersion={#AppVersion}.0
VersionInfoCompany={#AppPublisher}
VersionInfoDescription=GreenTechUP Windows graphics companion
VersionInfoProductName=GreenTechUP

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a &desktop shortcut"; GroupDescription: "Additional shortcuts:"; Flags: unchecked

[Files]
Source: "..\THIRD_PARTY_NOTICES.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "..\build\bin\Release\GreenTechUP-Capture.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\bin\Release\SDL3.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\bin\Release\SDL3-LICENSE.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\artifacts\publish\GreenTechUP.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\artifacts\publish\webgpu\*"; DestDir: "{app}\webgpu"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\build\bin\Release\GreenTechUP-Diagnostics.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\README.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "..\README_RU.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "..\docs\LAUNCHER_RU.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "..\docs\LAUNCHER_EN.md"; DestDir: "{app}\docs"; Flags: ignoreversion

[Icons]
Name: "{group}\GreenTechUP"; Filename: "{app}\GreenTechUP.exe"
Name: "{group}\GreenTechUP Diagnostics"; Filename: "{app}\GreenTechUP-Diagnostics.exe"
Name: "{autodesktop}\GreenTechUP"; Filename: "{app}\GreenTechUP.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\GreenTechUP.exe"; Description: "Launch GreenTechUP"; Flags: postinstall nowait skipifsilent
