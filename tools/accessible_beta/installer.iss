; Makes the installer. Run make_beta.ps1, which collects the files first.
#ifndef Stage
  #error Run make_beta.ps1
#endif
#define Name "Fritzing Accessible Beta"

[Setup]
AppId={{5B0C9B0E-6B55-4B0F-9B64-7E1F6D0C2A71}
AppName={#Name}
AppVersion={#Version}
AppVerName={#Name} {#Version} (unofficial)
VersionInfoVersion=1.0.8.0
; Only for this user, so that no administrator is needed and Fritzing can
; update its parts.
PrivilegesRequired=lowest
DefaultDirName={autopf}\{#Name}
DefaultGroupName={#Name}
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
LicenseFile={#Stage}\LICENSE.GPL3
InfoAfterFile={#Stage}\README.txt
UninstallDisplayIcon={app}\Fritzing.exe
OutputDir={#Output}
OutputBaseFilename=Fritzing-Accessible-Beta-{#Version}-Setup
Compression=lzma2/fast
SolidCompression=yes
LZMANumBlockThreads=4
WizardStyle=modern

[Tasks]
Name: desktopicon; Description: "Add a &desktop icon"; Flags: unchecked

[InstallDelete]
; parts that an older beta had and this one does not
Type: filesandordirs; Name: "{app}\fritzing-parts"

[Files]
Source: "{#Stage}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#Name}"; Filename: "{app}\Fritzing.exe"; WorkingDir: "{app}"
; Few computers know how to open a .md file
Name: "{group}\{#Name} Tutorial"; Filename: "{win}\notepad.exe"; Parameters: """{app}\tutorial.md"""
Name: "{group}\{#Name} Read Me"; Filename: "{app}\README.txt"
Name: "{autodesktop}\{#Name}"; Filename: "{app}\Fritzing.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\Fritzing.exe"; WorkingDir: "{app}"; Description: "Start {#Name}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
; Fritzing changes this folder when it updates its parts. Your own parts are in Documents.
Type: filesandordirs; Name: "{app}\fritzing-parts"
