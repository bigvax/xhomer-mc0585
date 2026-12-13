#define Base "xhomer-mc0585-" + AppVersion + "-windows-x64"
#define Root "..\dist\" + Base
[Setup]
AppId=bigvax.xhomer-mc0585
AppName=Xhomer MC 0585
AppVersion={#AppVersion}
AppPublisher=bigvax
AppPublisherURL=https://github.com/bigvax/xhomer-mc0585
DefaultDirName={localappdata}\Programs\Xhomer MC 0585
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
DisableProgramGroupPage=yes
OutputDir=..\dist
OutputBaseFilename={#Base}-setup
Compression=lzma2
SolidCompression=yes
UninstallDisplayIcon={app}\xhomer.exe

[Languages]
Name: "ru"; MessagesFile: "compiler:Languages\Russian.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Dirs]
Name: "{app}\PRODISKS"; Flags: uninsneveruninstall

[Files]
Source: "{#Root}\*"; Excludes: "\DISKS\*,\bat.ram,\xhomer.cfg"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs
Source: "{#Root}\DISKS\*.rd"; DestDir: "{app}\DISKS"; Flags: onlyifdoesntexist uninsneveruninstall
Source: "{#Root}\bat.ram"; DestDir: "{app}"; Flags: onlyifdoesntexist uninsneveruninstall
Source: "{#Root}\xhomer.cfg"; DestDir: "{app}"; Flags: onlyifdoesntexist uninsneveruninstall

[Icons]
Name: "{userprograms}\Xhomer MC 0585"; Filename: "{app}\xhomer.exe"; WorkingDir: "{app}"
