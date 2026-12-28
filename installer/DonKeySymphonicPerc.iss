; Instalador de Windows x64 para Don-Key Symphonic Perc (Inno Setup 6).

#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\build\DonKeySymphonicPerc_artefacts\Release"
#endif
#ifndef OutputDir
  #define OutputDir "..\dist"
#endif

[Setup]
AppId={{9F3C2D1A-7B4E-4A90-9C22-DONKEYSYMPHONIC}
AppName=Don-Key Symphonic Perc
AppVersion={#AppVersion}
AppVerName=Don-Key Symphonic Perc {#AppVersion}
AppPublisher=Don-Key Audio (Manuel Camargo)
AppPublisherURL=https://github.com/manueljcamargop/Don-Key-Symphonic-Perc
DefaultDirName={commonpf64}\Don-Key\Don-Key Symphonic Perc
DisableDirPage=yes
DirExistsWarning=no
UsePreviousAppDir=no
DisableProgramGroupPage=yes
DisableReadyPage=no
LicenseFile=..\LICENSE
OutputDir={#OutputDir}
OutputBaseFilename=Don-Key Symphonic Perc {#AppVersion} (Windows x64) Instalador
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern
UninstallDisplayName=Don-Key Symphonic Perc {#AppVersion} (VST3 / Standalone)
UninstallFilesDir={commonpf64}\Don-Key\Don-Key Symphonic Perc
VersionInfoCompany=Don-Key Audio
VersionInfoDescription=Instalador de Don-Key Symphonic Perc
VersionInfoProductName=Don-Key Symphonic Perc
VersionInfoProductVersion={#AppVersion}

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#SourceDir}\VST3\Don Key Symphonic Perc.vst3\*"; DestDir: "{commoncf64}\VST3\Don Key Symphonic Perc.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#SourceDir}\Standalone\Don Key Symphonic Perc.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Don-Key Audio\Don-Key Symphonic Perc"; Filename: "{app}\Don Key Symphonic Perc.exe"

[InstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Don Key Symphonic Perc.vst3"

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Don Key Symphonic Perc.vst3"
