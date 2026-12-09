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
AppName=Don Key Symphonic Perc
AppVersion={#AppVersion}
AppVerName=Don Key Symphonic Perc {#AppVersion}
AppPublisher=Manuel Camargo (Don-Key Plugins)
AppPublisherURL=https://github.com/manueljcamargop/Don-Key-Symphonic-Perc
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=no
LicenseFile=..\LICENSE
OutputDir={#OutputDir}
OutputBaseFilename=DonKeySymphonicPerc-{#AppVersion}-Windows-x64-Setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern
UninstallDisplayName=Don Key Symphonic Perc {#AppVersion} (VST3 + App)
UninstallFilesDir={commonpf64}\Don-Key\Don Key Symphonic Perc

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#SourceDir}\VST3\Don Key Symphonic Perc.vst3\*"; DestDir: "{commoncf64}\VST3\Don Key Symphonic Perc.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#SourceDir}\Standalone\Don Key Symphonic Perc.exe"; DestDir: "{commonpf64}\Don-Key\Don Key Symphonic Perc"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Don-Key Plugins\Don Key Symphonic Perc"; Filename: "{commonpf64}\Don-Key\Don Key Symphonic Perc\Don Key Symphonic Perc.exe"

[InstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Don Key Symphonic Perc.vst3"

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Don Key Symphonic Perc.vst3"
