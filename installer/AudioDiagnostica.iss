; Installer di Audio Diagnostica (Inno Setup 6).
; Compilazione: scripts\build.ps1 -Installer  (passa AppVersion e StageDir)

#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#ifndef StageDir
  #define StageDir "..\build\stage"
#endif
#define AppName "Audio Diagnostica"
#define AppExe "Audio Diagnostica.exe"
#define AppUrl "https://github.com/WaxStefanoMusic/Audio.Diagnostica"

[Setup]
AppId={{8D1F6C0A-5B7E-4E0B-9C55-A1D10A6D1A57}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=WaxStefano Music
AppPublisherURL={#AppUrl}
AppSupportURL={#AppUrl}/issues
AppUpdatesURL={#AppUrl}/releases
VersionInfoVersion={#AppVersion}
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
PrivilegesRequired=admin
; /CURRENTUSER da riga di comando installa la sola app senza privilegi di amministratore
PrivilegesRequiredOverridesAllowed=commandline
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
OutputBaseFilename=AudioDiagnostica-Setup
SetupIconFile=icon.ico
UninstallDisplayIcon={app}\{#AppExe}
Compression=lzma2/max
SolidCompression=yes
; Procedura guidata moderna: segue la scala DPI dello schermo e la finestra si puo' ridimensionare
WizardStyle=modern
WizardResizable=yes
WizardSizePercent=110,110
; Mai chiudere da soli un DAW aperto: i file in uso vengono sostituiti al riavvio
CloseApplications=no

[Languages]
Name: "it"; MessagesFile: "compiler:Languages\Italian.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[CustomMessages]
it.CompApp=App per Windows (analisi di file audio)
en.CompApp=Windows app (audio file analysis)
it.CompVst3=Plugin VST3 per FL Studio e altri DAW
en.CompVst3=VST3 plugin for FL Studio and other DAWs
it.TypeFull=Installazione completa
en.TypeFull=Full installation
it.TypeCustom=Installazione personalizzata
en.TypeCustom=Custom installation
it.NoWebView2=Su questo computer manca Microsoft Edge WebView2 Runtime, che serve per mostrare l'interfaccia.%n%nSu Windows 11 e' gia' incluso. Su Windows 10 si scarica gratis dal sito Microsoft (cerca "WebView2 Runtime").%n%nPuoi proseguire con l'installazione e aggiungerlo dopo.
en.NoWebView2=Microsoft Edge WebView2 Runtime is missing on this computer and is needed to show the interface.%n%nIt is included in Windows 11. On Windows 10 it is a free download from Microsoft (search "WebView2 Runtime").%n%nYou can continue and add it later.

[Types]
Name: "full"; Description: "{cm:TypeFull}"
Name: "custom"; Description: "{cm:TypeCustom}"; Flags: iscustom

[Components]
Name: "app"; Description: "{cm:CompApp}"; Types: full custom; Flags: fixed
Name: "vst3"; Description: "{cm:CompVst3}"; Types: full

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#StageDir}\app\{#AppExe}"; DestDir: "{app}"; Flags: ignoreversion; Components: app
Source: "{#StageDir}\vst3\Audio Diagnostica.vst3\*"; DestDir: "{commoncf64}\VST3\Audio Diagnostica.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs restartreplace uninsrestartdelete; Components: vst3

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{app}\{#AppExe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent
; Dopo un aggiornamento automatico l'app riparte da sola, senza privilegi di amministratore
Filename: "{app}\{#AppExe}"; Flags: nowait runasoriginaluser; Check: IsAutoUpdate

[Code]
function IsAutoUpdate: Boolean;
var
  I: Integer;
begin
  Result := False;
  for I := 1 to ParamCount do
    if CompareText(ParamStr(I), '/AUTOUPDATE') = 0 then
      Result := True;
end;

function HasWebView2: Boolean;
var
  Version: String;
begin
  Result :=
    (RegQueryStringValue(HKLM, 'SOFTWARE\WOW6432Node\Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}', 'pv', Version) and (Version <> '') and (Version <> '0.0.0.0')) or
    (RegQueryStringValue(HKCU, 'Software\Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}', 'pv', Version) and (Version <> '') and (Version <> '0.0.0.0'));
end;

function InitializeSetup: Boolean;
begin
  Result := True;
  if (not HasWebView2) and (not WizardSilent) then
    MsgBox(CustomMessage('NoWebView2'), mbInformation, MB_OK);
end;
