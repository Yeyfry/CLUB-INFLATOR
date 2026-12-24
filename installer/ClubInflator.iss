; Instalador de Windows de CLUB-INFLATOR (Inno Setup 6).
; Lo compila GitHub Actions:  ISCC /DAppVersion=1.0.0 /DVst3Dir=<ruta al .vst3> installer\ClubInflator.iss

#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#ifndef Vst3Dir
  #define Vst3Dir "..\build\ClubInflator_artefacts\Release\VST3\CLUB-INFLATOR.vst3"
#endif

[Setup]
; No cambies AppId: es lo que permite actualizar encima y desinstalar.
AppId={{7E0C5C1E-3B0A-4E53-9B7B-6C1A5D0F2C11}
AppName=CLUB-INFLATOR
AppVersion={#AppVersion}
AppVerName=CLUB-INFLATOR {#AppVersion} (VST3)
AppPublisher=The Headquarters
VersionInfoVersion={#AppVersion}
VersionInfoDescription=Instalador de CLUB-INFLATOR VST3
DefaultDirName={commoncf64}\VST3\CLUB-INFLATOR.vst3
; La carpeta estándar de VST3 es fija: todos los DAW la revisan, así que no se pregunta.
DisableWelcomePage=no
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=yes
DirExistsWarning=no
UsePreviousAppDir=no
CreateAppDir=yes
UninstallFilesDir={commonpf64}\CLUB-INFLATOR
UninstallDisplayName=CLUB-INFLATOR (VST3)
UninstallDisplayIcon={commonpf64}\CLUB-INFLATOR\club-inflator.ico
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
; Si un DAW tiene el plugin abierto, ofrece cerrarlo antes de copiar.
CloseApplications=yes
CloseApplicationsFilter=*.vst3,*.dll,*.exe
RestartApplications=no
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
SetupIconFile=club-inflator.ico
WizardImageFile=wizard-side.bmp
WizardSmallImageFile=wizard-small.bmp
OutputDir=..\dist-installer
OutputBaseFilename=CLUB-INFLATOR-Instalador-Windows

[Languages]
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Messages]
es.FinishedLabelNoIcons=CLUB-INFLATOR ya está instalado.%n%nAbre tu DAW y vuelve a escanear los plugins. En FL Studio: Options > Manage plugins > Find installed plugins.
en.FinishedLabelNoIcons=CLUB-INFLATOR is installed.%n%nOpen your DAW and rescan plugins. In FL Studio: Options > Manage plugins > Find installed plugins.

[InstallDelete]
; Limpia una versión anterior para no mezclar archivos.
Type: filesandordirs; Name: "{app}\Contents"

[Files]
Source: "{#Vst3Dir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "club-inflator.ico"; DestDir: "{commonpf64}\CLUB-INFLATOR"; Flags: ignoreversion

[UninstallDelete]
Type: dirifempty; Name: "{app}"
Type: dirifempty; Name: "{commonpf64}\CLUB-INFLATOR"
