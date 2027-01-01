#ifndef SourceDir
 #define SourceDir "..\dist\ClipForge"
#endif
#ifndef AppVersion
 #define AppVersion "1.8.0"
#endif
[Setup]
AppId={{C38E01B3-9388-4B47-ACE2-04EB912F4160}
AppName=ClipForge
AppVersion={#AppVersion}
AppVerName=ClipForge 1.8.0
AppPublisher=ClipForge contributors
AppPublisherURL=https://github.com/Lololegeek/ClipForge
AppSupportURL=https://github.com/Lololegeek/ClipForge/issues
AppUpdatesURL=https://github.com/Lololegeek/ClipForge/releases/latest
DefaultDirName={localappdata}\Programs\ClipForge
DefaultGroupName=ClipForge
PrivilegesRequired=lowest
MinVersion=10.0.19045
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\dist
OutputBaseFilename=ClipForge-Setup-x64
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
SetupIconFile=..\assets\ClipForge.ico
VersionInfoVersion={#AppVersion}
UninstallDisplayIcon={app}\ClipForge.exe
LicenseFile=..\LICENSE
CloseApplications=yes
SetupLogging=yes
; .cfclip association below: Explorer refreshes its icons and verbs after install and uninstall.
ChangesAssociations=yes
[Languages]
Name: "french"; MessagesFile: "compiler:Languages\French.isl"
[Tasks]
Name: "desktopicon"; Description: "Créer un raccourci sur le bureau"; Flags: unchecked
Name: "startup"; Description: "Démarrer ClipForge dans la zone de notification à l'ouverture de session"; Flags: unchecked
[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs; Excludes: "core_tests.exe,media_tests.exe,archive_tests.exe,kill_tests.exe,share_tests.exe,export_tests.exe,speech_tests.exe,crosshair_tests.exe,cfclip.exe,ClipForgeFixture.exe,ClipForge-Fixed.exe,Qt6Test.dll,qoffscreen.dll,*.pdb"
[Icons]
Name: "{group}\ClipForge"; Filename: "{app}\ClipForge.exe"; IconFilename: "{app}\ClipForge.ico"; AppUserModelID: "ClipForge.Desktop"
Name: "{autodesktop}\ClipForge"; Filename: "{app}\ClipForge.exe"; IconFilename: "{app}\ClipForge.ico"; AppUserModelID: "ClipForge.Desktop"; Tasks: desktopicon
[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "ClipForge"; ValueData: """{app}\ClipForge.exe"" --headless"; Tasks: startup; Flags: uninsdeletevalue
; .cfclip files open in ClipForge, with "Exporter en MP4" in their right-click menu. Same keys as
; src/platform/FileAssociation.cpp, which writes them again at launch after an in-app update.
Root: HKCU; Subkey: "Software\Classes\.cfclip"; ValueType: string; ValueName: ""; ValueData: "ClipForge.cfclip"; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\Classes\.cfclip\OpenWithProgids"; ValueType: string; ValueName: "ClipForge.cfclip"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\.cfclip"; Flags: uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Classes\ClipForge.cfclip"; ValueType: string; ValueName: ""; ValueData: "Clip ClipForge"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\ClipForge.cfclip"; ValueType: string; ValueName: "FriendlyTypeName"; ValueData: "Clip ClipForge"
Root: HKCU; Subkey: "Software\Classes\ClipForge.cfclip\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\ClipForge.exe,0"
Root: HKCU; Subkey: "Software\Classes\ClipForge.cfclip\shell"; ValueType: string; ValueName: ""; ValueData: "open"
Root: HKCU; Subkey: "Software\Classes\ClipForge.cfclip\shell\open"; ValueType: string; ValueName: "MUIVerb"; ValueData: "Ouvrir avec ClipForge"
Root: HKCU; Subkey: "Software\Classes\ClipForge.cfclip\shell\open"; ValueType: string; ValueName: "Icon"; ValueData: "{app}\ClipForge.exe,0"
Root: HKCU; Subkey: "Software\Classes\ClipForge.cfclip\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\ClipForge.exe"" ""%1"""
Root: HKCU; Subkey: "Software\Classes\ClipForge.cfclip\shell\exportmp4"; ValueType: string; ValueName: "MUIVerb"; ValueData: "Exporter en MP4 avec ClipForge"
Root: HKCU; Subkey: "Software\Classes\ClipForge.cfclip\shell\exportmp4"; ValueType: string; ValueName: "Icon"; ValueData: "{app}\ClipForge.exe,0"
Root: HKCU; Subkey: "Software\Classes\ClipForge.cfclip\shell\exportmp4\command"; ValueType: string; ValueName: ""; ValueData: """{app}\ClipForge.exe"" --export-mp4 ""%1"""
[Run]
Filename: "{app}\ClipForge.exe"; Parameters: "--headless"; Flags: nowait; Check: Relaunch
Filename: "{app}\ClipForge.exe"; Description: "Lancer ClipForge"; Flags: nowait postinstall skipifsilent unchecked

[Code]
function Relaunch: Boolean;
begin
  Result := ExpandConstant('{param:relaunch|0}') = '1';
end;
