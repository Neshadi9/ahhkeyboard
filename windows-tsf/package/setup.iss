#ifndef AhhVersion
  #error AhhVersion must match the native package manifest
#endif

[Setup]
AppId={{159E2F22-DB05-4763-B7A7-08B89C176D61}
AppName=Ahh Ethiopic Keyboard
AppVersion={#AhhVersion}
AppPublisher=Ahh Keyboard Project
DefaultDirName={commonpf64}\Ahh Keyboard
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64os
ArchitecturesInstallIn64BitMode=x64os
MinVersion=10.0
OutputBaseFilename=AhhEthiopicKeyboard-Setup-{#AhhVersion}-x64
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
CloseApplications=yes
CloseApplicationsFilter=AhhKeyboard.dll
RestartApplications=no
SetupLogging=yes
UninstallDisplayName=Ahh Ethiopic Keyboard
VersionInfoVersion={#AhhVersion}
VersionInfoProductName=Ahh Ethiopic Keyboard

[Files]
Source: "..\..\dist\AhhKeyboard\x64\AhhKeyboard.dll"; DestDir: "{app}\x64"; Flags: 64bit regserver replacesameversion
Source: "..\..\dist\AhhKeyboard\x86\AhhKeyboard.dll"; DestDir: "{app}\x86"; Flags: 32bit regserver replacesameversion
Source: "..\..\dist\AhhKeyboard\nlohmann-json-LICENSE.MIT"; DestDir: "{app}"; Flags: ignoreversion

[Messages]
FinishedLabel=Ahh Ethiopic Keyboard is installed. Add Amharic (Ethiopia) in Windows language settings if needed. Then press Win+Space and select Ahh Ethiopic Keyboard. Reopen your editor to start typing.

[Run]
Filename: "ms-settings:regionlanguage"; Description: "Open Windows language settings"; Flags: postinstall shellexec runasoriginaluser skipifsilent nowait

[Code]
const
  ComServerKey = 'Software\Classes\CLSID\{43DE28C4-96BB-44F6-87BD-C98298C29EE7}\InprocServer32';

function RegistrationConflicts(RootKey: Integer; ExpectedPath: String): Boolean;
var
  RegisteredPath: String;
begin
  Result := False;
  if RegQueryStringValue(RootKey, ComServerKey, '', RegisteredPath) then
    Result := (RegisteredPath <> '') and (CompareText(RegisteredPath, ExpectedPath) <> 0);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  Target: String;
begin
  Target := ExpandConstant('{app}');
  Result := '';
  if CompareText(Target, ExpandConstant('{commonpf64}\Ahh Keyboard')) <> 0 then
    Result := 'Install Ahh Ethiopic Keyboard in its default Program Files folder.'
  else if FileExists(Target + '\Uninstall.ps1') then
    Result := 'A PowerShell development build is present. Switch to another keyboard, close apps using Ahh, and run this command in Windows PowerShell as administrator:' + #13#10#13#10 +
      'powershell.exe -NoProfile -ExecutionPolicy Bypass -File "' + Target + '\Uninstall.ps1"' + #13#10#13#10 +
      'If a keyboard DLL is still in use, sign out and back in before retrying. Then run this setup again.'
  else if RegistrationConflicts(HKLM64, Target + '\x64\AhhKeyboard.dll') or
          RegistrationConflicts(HKLM32, Target + '\x86\AhhKeyboard.dll') then
    Result := 'Ahh Ethiopic Keyboard is registered from another folder. Uninstall that copy before continuing.';
end;
