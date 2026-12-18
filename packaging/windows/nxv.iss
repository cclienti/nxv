; Inno Setup script of the NxV installer. The CI runs it on the folder made by
; windeployqt:
;   iscc /DAppVersion=0.63 /DSourceDir=dist\nxv /DOutputDir=dist packaging\windows\nxv.iss

#ifndef AppVersion
  #define AppVersion "0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\..\dist\nxv"
#endif
#ifndef OutputDir
  #define OutputDir "..\..\dist"
#endif

[Setup]
AppId={{6F0B8C52-3E4A-4D6B-9C1E-7A2D5B8F4E31}
AppName=NxV
AppVersion={#AppVersion}
AppPublisher=Christophe Clienti
AppPublisherURL=https://github.com/cclienti/nxv
DefaultDirName={autopf}\NxV
DefaultGroupName=NxV
DisableProgramGroupPage=yes
; Installs for all users, or only for the current one without admin rights.
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
LicenseFile=..\..\COPYING
SetupIconFile=nxv.ico
UninstallDisplayIcon={app}\nxv.exe
OutputDir={#OutputDir}
OutputBaseFilename=NxV-{#AppVersion}-setup-x64
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern

[Tasks]
Name: desktopicon; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\NxV"; Filename: "{app}\nxv.exe"
Name: "{group}\{cm:UninstallProgram,NxV}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\NxV"; Filename: "{app}\nxv.exe"; Tasks: desktopicon

; Offers NxV in the "Open with" menu of the image files, without taking over
; their default application.
[Registry]
Root: HKA; Subkey: "Software\Classes\Applications\nxv.exe"; ValueType: string; ValueName: "FriendlyAppName"; ValueData: "NxV"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\Applications\nxv.exe\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\nxv.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\Applications\nxv.exe\SupportedTypes"; ValueType: string; ValueName: ".png"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\Applications\nxv.exe\SupportedTypes"; ValueType: string; ValueName: ".jpg"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\Applications\nxv.exe\SupportedTypes"; ValueType: string; ValueName: ".jpeg"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\Applications\nxv.exe\SupportedTypes"; ValueType: string; ValueName: ".bmp"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\Applications\nxv.exe\SupportedTypes"; ValueType: string; ValueName: ".gif"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\Applications\nxv.exe\SupportedTypes"; ValueType: string; ValueName: ".tif"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\Applications\nxv.exe\SupportedTypes"; ValueType: string; ValueName: ".tiff"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\Applications\nxv.exe\SupportedTypes"; ValueType: string; ValueName: ".pgm"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\Applications\nxv.exe\SupportedTypes"; ValueType: string; ValueName: ".ppm"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\Applications\nxv.exe\SupportedTypes"; ValueType: string; ValueName: ".pbm"; ValueData: ""

[Run]
Filename: "{app}\nxv.exe"; Description: "{cm:LaunchProgram,NxV}"; Flags: nowait postinstall skipifsilent
