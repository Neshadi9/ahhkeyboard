#Requires -RunAsAdministrator
[CmdletBinding(SupportsShouldProcess = $true)]
param()
$ErrorActionPreference = 'Stop'
if (-not [Environment]::Is64BitOperatingSystem -or -not [Environment]::Is64BitProcess) { throw 'Run this installer in 64-bit PowerShell on 64-bit Windows.' }
$installRoot = [IO.Path]::GetFullPath((Join-Path $env:ProgramW6432 'Ahh Keyboard'))
$manifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'manifest.json') -Raw | ConvertFrom-Json
if ($manifest.service -ne '{43DE28C4-96BB-44F6-87BD-C98298C29EE7}') { throw 'Unexpected package identity.' }
foreach ($view in @([Microsoft.Win32.RegistryView]::Registry64, [Microsoft.Win32.RegistryView]::Registry32)) {
    $hive = [Microsoft.Win32.RegistryKey]::OpenBaseKey([Microsoft.Win32.RegistryHive]::LocalMachine, $view)
    try {
        $key = $hive.OpenSubKey('Software\Classes\CLSID\{43DE28C4-96BB-44F6-87BD-C98298C29EE7}\InprocServer32')
        if ($key) {
            try { $existing = $key.GetValue('') } finally { $key.Dispose() }
            if ($existing) { throw "An Ahh COM registration already points to $existing. Remove that development installation before installing this package." }
        }
    } finally { $hive.Dispose() }
}
foreach ($architecture in @('x64','x86')) {
    $relative = $architecture + '\AhhKeyboard.dll'
    $dll = Join-Path $PSScriptRoot $relative
    if ((Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash -ne $manifest.sha256.$relative) { throw "Package hash mismatch: $relative" }
}
if (Test-Path -LiteralPath $installRoot) { throw "An installation directory already exists: $installRoot. Uninstall the existing development version first." }
if (-not $PSCmdlet.ShouldProcess($installRoot, 'Copy and register the x64/x86 Ahh Ethiopic Keyboard')) { return }
$registered = [Collections.Generic.List[string]]::new()
function Invoke-Registration([string]$architecture, [switch]$Remove) {
    $systemFolder = if ($architecture -eq 'x64') { 'System32' } else { 'SysWOW64' }
    $registrar = Join-Path $env:SystemRoot ($systemFolder + '\regsvr32.exe')
    $dll = Join-Path $installRoot ($architecture + '\AhhKeyboard.dll')
    $arguments = @('/s')
    if ($Remove) { $arguments += '/u' }
    $arguments += '"' + $dll + '"'
    $process = Start-Process -FilePath $registrar -ArgumentList $arguments -WindowStyle Hidden -Wait -PassThru
    if ($process.ExitCode -ne 0) { throw "Registration operation failed for $architecture (regsvr32 exit $($process.ExitCode))." }
}
try {
    foreach ($architecture in @('x64','x86')) {
        $folder = Join-Path $installRoot $architecture
        New-Item -ItemType Directory -Path $folder -Force | Out-Null
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot ($architecture + '\AhhKeyboard.dll')) -Destination (Join-Path $folder 'AhhKeyboard.dll')
    }
    foreach ($file in @('manifest.json','Uninstall.ps1','README.md','nlohmann-json-LICENSE.MIT')) {
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot $file) -Destination (Join-Path $installRoot $file)
    }
    foreach ($architecture in @('x64','x86')) { $registered.Add($architecture); Invoke-Registration $architecture }
} catch {
    $failure = $_
    $rollbackFailed = $false
    foreach ($architecture in $registered) {
        try { Invoke-Registration $architecture -Remove } catch { $rollbackFailed = $true; Write-Warning $_ }
    }
    if (-not $rollbackFailed) {
        $expectedRoot = [IO.Path]::GetFullPath((Join-Path $env:ProgramW6432 'Ahh Keyboard'))
        if ($installRoot -ne $expectedRoot) { throw 'Unexpected cleanup target.' }
        if (Test-Path -LiteralPath $installRoot) { Remove-Item -LiteralPath $installRoot -Recurse -Force }
    } else { Write-Warning "Rollback was incomplete. Files were retained at $installRoot for removal with Uninstall.ps1." }
    throw $failure
}
Write-Output 'Ahh Ethiopic Keyboard is registered. It appears under Amharic in Windows language settings. Select Ahh Ethiopic Keyboard with Win+Space.'
Write-Output 'Close and reopen applications before testing. A sign-out may be needed for Windows to refresh its input-method list.'
