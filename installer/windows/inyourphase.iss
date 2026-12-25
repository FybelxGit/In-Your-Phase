; Inno Setup script for In-Your-Phase (Windows, 64-bit).  iscc /DAppVersion=0.1.0 /DDist=<abs path to dist> installer\windows\inyourphase.iss
[Setup]
AppId={{A61D3B0E-72C9-4F58-8E14-5B90C7D2F3A6}
AppName=In-Your-Phase
AppVersion={#AppVersion}
AppPublisher=Fybel Audio
DefaultDirName={commonpf64}\Fybel Audio\In-Your-Phase
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputBaseFilename=In-Your-Phase-{#AppVersion}-Windows-Setup
OutputDir={#Dist}\..\installer-out
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
SetupIconFile=inyourphase.ico
WizardImageFile=welcome.bmp
WizardSmallImageFile=header.bmp
CloseApplications=yes
[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "de"; MessagesFile: "compiler:Languages\German.isl"
[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom
[Components]
Name: "vst3"; Description: "VST3 (FL Studio, Ableton Live, Cubase ...)"; Types: full custom
Name: "clap"; Description: "CLAP (Bitwig, Reaper, FL Studio 2024+ ...)"; Types: full
[Files]
Source: "{#Dist}\VST3\In-Your-Phase.vst3\*"; DestDir: "{commoncf64}\VST3\In-Your-Phase.vst3"; Components: vst3; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "{#Dist}\CLAP\In-Your-Phase.clap"; DestDir: "{commoncf64}\CLAP"; Components: clap; Flags: ignoreversion
