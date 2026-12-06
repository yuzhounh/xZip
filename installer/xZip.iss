; **************** NanaZip Modification Start ****************
; MyAppVersion and PublishDirectory must be supplied via /D defines from the build script.
; Hardcoded fallback values are intentionally absent to prevent stale installers.
#ifndef MyAppVersion
  #error "MyAppVersion must be provided via /DMyAppVersion=<version>"
#endif
#ifndef PublishDirectory
  #error "PublishDirectory must be provided via /DPublishDirectory=<path>"
#endif
; **************** NanaZip Modification End ****************

#ifndef EnableShellIdentity
  #error "EnableShellIdentity must be supplied by build-custom.ps1"
#endif

#define MyAppName "xZip"
#define MyAppPublisher "Jing Wang"
#define MyAppURL "https://github.com/yuzhounh/xZip"
#define MyAppExeName "xZip.exe"
; **************** NanaZip Modification Start ****************
#define MyShellCLSID "{{7E83CDFA-8DB2-4FE6-9F09-30AC0D52C07D}"
; **************** NanaZip Modification End ****************

[Setup]
AppId={{9B78B446-4B81-43FA-A3FD-37B8F9A1B2E0}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}/issues
AppUpdatesURL={#MyAppURL}/releases
DefaultDirName={localappdata}\Programs\xZip
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\dist
OutputBaseFilename=xZip-v{#MyAppVersion}-win-x64-Setup
; **************** NanaZip Modification Start ****************
; Use the same generated alpha icon as the application and its shortcuts.
SetupIconFile=..\src\Assets\NanaZip.ico
; **************** NanaZip Modification End ****************
UninstallDisplayIcon={app}\{#MyAppExeName}
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
; **************** NanaZip Modification Start ****************
; Require the user to exit xZip rather than forcibly closing it.
CloseApplications=no
; **************** NanaZip Modification End ****************
RestartApplications=no
; **************** NanaZip Modification Start ****************
ChangesAssociations=yes
; **************** NanaZip Modification End ****************
; **************** NanaZip Modification Start ****************
VersionInfoVersion={#MyAppVersion}
VersionInfoTextVersion={#MyAppVersion}
; **************** NanaZip Modification End ****************
VersionInfoCompany={#MyAppPublisher}
VersionInfoDescription={#MyAppName} Setup
VersionInfoProductName={#MyAppName}
VersionInfoProductVersion={#MyAppVersion}
VersionInfoProductTextVersion={#MyAppVersion}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "创建桌面快捷方式"; GroupDescription: "附加快捷方式："; Flags: unchecked

[Files]
Source: "{#PublishDirectory}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
; **************** NanaZip Modification Start ****************
Source: "..\scripts\get-install-occupancy.ps1"; Flags: dontcopy
; **************** NanaZip Modification End ****************

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Registry]
; **************** NanaZip Modification Start ****************
; Keep Open with labels concise, including the cached description from older builds.
Root: HKCU; Subkey: "Software\Classes\Applications\{#MyAppExeName}"; ValueType: string; ValueName: "FriendlyAppName"; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue
; Windows can resolve the default-app label from the archive ProgID as well.
Root: HKCU; Subkey: "Software\Classes\xZip.Archive\Application"; ValueType: string; ValueName: "ApplicationName"; ValueData: "{#MyAppName}"
Root: HKCU; Subkey: "Software\Classes\xZip.Archive\Application"; ValueType: string; ValueName: "ApplicationIcon"; ValueData: """{app}\{#MyAppExeName}"",0"
Root: HKCU; Subkey: "Software\Classes\Local Settings\Software\Microsoft\Windows\Shell\MuiCache"; ValueType: string; ValueName: "{app}\{#MyAppExeName}.FriendlyAppName"; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue
; Native per-user integration; Windows 11 exposes it under Show more options.
; Remove only this installer's former static command when upgrading.
Root: HKCU; Subkey: "Software\Classes\*\shell\xZip\command"; ValueType: none; Flags: deletekey
Root: HKCU; Subkey: "Software\Classes\CLSID\{#MyShellCLSID}"; ValueType: string; ValueData: "xZip Shell Extension"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\CLSID\{#MyShellCLSID}\InprocServer32"; ValueType: string; ValueData: "{app}\NanaZip.ShellExtension.dll"
Root: HKCU; Subkey: "Software\Classes\CLSID\{#MyShellCLSID}\InprocServer32"; ValueType: string; ValueName: "ThreadingModel"; ValueData: "Apartment"
; Replace the former static verb's default caption as well as its MUI caption.
Root: HKCU; Subkey: "Software\Classes\*\shell\xZip"; ValueType: string; ValueData: "xZip"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\*\shell\xZip"; ValueType: string; ValueName: "MUIVerb"; ValueData: "xZip"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\*\shell\xZip"; ValueType: string; ValueName: "ExplorerCommandHandler"; ValueData: "{#MyShellCLSID}"
Root: HKCU; Subkey: "Software\Classes\*\shell\xZip"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKCU; Subkey: "Software\Classes\*\shell\xZip"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\{#MyAppExeName}"",0"
Root: HKCU; Subkey: "Software\Classes\Directory\shell\xZip"; ValueType: string; ValueData: "xZip"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\Directory\shell\xZip"; ValueType: string; ValueName: "MUIVerb"; ValueData: "xZip"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\Directory\shell\xZip"; ValueType: string; ValueName: "ExplorerCommandHandler"; ValueData: "{#MyShellCLSID}"
Root: HKCU; Subkey: "Software\Classes\Directory\shell\xZip"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKCU; Subkey: "Software\Classes\Directory\shell\xZip"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\{#MyAppExeName}"",0"
; **************** NanaZip Modification End ****************

; File associations for .7z, .zip, .rar, .tar, .gz
Root: HKCU; Subkey: "Software\Classes\.7z\OpenWithProgids"; ValueType: none; ValueName: "xZip.Archive"; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\Classes\.zip\OpenWithProgids"; ValueType: none; ValueName: "xZip.Archive"; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\Classes\.rar\OpenWithProgids"; ValueType: none; ValueName: "xZip.Archive"; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\Classes\.tar\OpenWithProgids"; ValueType: none; ValueName: "xZip.Archive"; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\Classes\.gz\OpenWithProgids"; ValueType: none; ValueName: "xZip.Archive"; Flags: uninsdeletevalue

Root: HKCU; Subkey: "Software\Classes\xZip.Archive"; ValueType: string; ValueData: "xZip 压缩文件"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\xZip.Archive\DefaultIcon"; ValueType: string; ValueData: """{app}\{#MyAppExeName}"",0"
; **************** NanaZip Modification Start ****************
; Only the association entry opts into the user's extract-on-open setting.
Root: HKCU; Subkey: "Software\Classes\xZip.Archive\shell\open\command"; ValueType: string; ValueData: """{app}\{#MyAppExeName}"" ""%1"" -open"
; **************** NanaZip Modification End ****************

[Run]
; **************** NanaZip Modification Start ****************
; Register the identity-only sparse package so Windows 11 shows the xZip cascade in
; the top-level context menu (like 360 Zip). Signed per-user registration; failure
; leaves the classic "Show more options" entry working.
#if Int(EnableShellIdentity) == 1
Filename: "powershell.exe"; Parameters: "-NoProfile -ExecutionPolicy Bypass -Command ""Get-AppxPackage -Name 'xZip.ShellExtension' | Remove-AppxPackage -ErrorAction SilentlyContinue; Add-AppxPackage -Path '{app}\xZip.ShellExtension.msix' -ExternalLocation '{app}'"""; StatusMsg: "正在注册 Windows 11 右键菜单..."; Flags: runhidden waituntilterminated; MinVersion: 10.0.22000
#else
; Switching from an earlier local build must also remove its first-level menu identity.
Filename: "powershell.exe"; Parameters: "-NoProfile -ExecutionPolicy Bypass -Command ""Get-AppxPackage -Name 'xZip.ShellExtension' | Remove-AppxPackage -ErrorAction SilentlyContinue"""; Flags: runhidden waituntilterminated; MinVersion: 10.0.22000
#endif
; **************** NanaZip Modification End ****************
Filename: "{app}\{#MyAppExeName}"; Description: "启动 {#MyAppName}"; Flags: nowait postinstall skipifsilent

; **************** NanaZip Modification Start ****************
[UninstallRun]
Filename: "powershell.exe"; Parameters: "-NoProfile -ExecutionPolicy Bypass -Command ""Get-AppxPackage -Name 'xZip.ShellExtension' | Remove-AppxPackage"""; Flags: runhidden waituntilterminated; RunOnceId: "RemoveSparsePackage"; MinVersion: 10.0.22000
; **************** NanaZip Modification End ****************

[Code]
{ **************** NanaZip Modification Start **************** }
function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  InstallRoot, CheckScript, PowerShell, Params: String;
  ExitCode: Integer;
begin
  Result := '';
  InstallRoot := AddBackslash(ExpandConstant('{app}'));
  if not (FileExists(InstallRoot + '{#MyAppExeName}') or
          FileExists(InstallRoot + 'NanaZip.Universal.Windows.exe') or
          FileExists(InstallRoot + 'NanaZip.Universal.Console.exe') or
          FileExists(InstallRoot + 'NanaZip.ShellExtension.dll')) then
    Exit;

  CheckScript := ExpandConstant('{tmp}\get-install-occupancy.ps1');
  try
    if not FileExists(CheckScript) then
      ExtractTemporaryFile('get-install-occupancy.ps1');
  except
    Log(GetExceptionMessage);
    Result := 'Setup could not prepare the xZip usage check.';
    Exit;
  end;

  Params := '-NoProfile -NonInteractive -ExecutionPolicy Bypass -File "' +
    CheckScript + '" -InstallRoot "' + InstallRoot + '." -CheckOnly';
  PowerShell := ExpandConstant('{sysnative}\WindowsPowerShell\v1.0\powershell.exe');
  if not FileExists(PowerShell) then
    PowerShell := ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe');
  if not Exec(PowerShell, Params, '', SW_HIDE, ewWaitUntilTerminated, ExitCode) then
  begin
    Log('Unable to launch the xZip usage check. Windows error ' + IntToStr(ExitCode));
    Result := 'Setup could not check whether xZip files are in use.';
  end
  else if ExitCode = 10 then
    Result := 'xZip files in the destination are in use. Close xZip. If File Explorer still holds the xZip menu, restart File Explorer before retrying.'
  else if ExitCode <> 0 then
  begin
    Log('The xZip usage check returned ' + IntToStr(ExitCode));
    Result := 'Setup could not check whether xZip files are in use.';
  end;
end;
{ **************** NanaZip Modification End **************** }
