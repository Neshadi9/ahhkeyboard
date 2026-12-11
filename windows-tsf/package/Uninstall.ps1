#Requires -RunAsAdministrator
[CmdletBinding(SupportsShouldProcess = $true)]
param()
$ErrorActionPreference = 'Stop'
if (-not [Environment]::Is64BitProcess) { throw 'Run this script in 64-bit PowerShell.' }
$installRoot = [IO.Path]::GetFullPath((Join-Path $env:ProgramW6432 'Ahh Keyboard'))
if (-not (Test-Path -LiteralPath $installRoot)) { Write-Output 'Ahh Keyboard is not installed at the expected location.'; return }
$manifest = Get-Content -LiteralPath (Join-Path $installRoot 'manifest.json') -Raw | ConvertFrom-Json
if ($manifest.service -ne '{43DE28C4-96BB-44F6-87BD-C98298C29EE7}') { throw 'The installation identity does not match. No files were removed.' }
if (-not $PSCmdlet.ShouldProcess($installRoot, 'Unregister and remove Ahh Ethiopic Keyboard')) { return }
foreach ($architecture in @('x86','x64')) {
    $systemFolder = if ($architecture -eq 'x64') { 'System32' } else { 'SysWOW64' }
    $dll = Join-Path $installRoot ($architecture + '\AhhKeyboard.dll')
    if (-not (Test-Path -LiteralPath $dll)) { continue }
    $registrar = Join-Path $env:SystemRoot ($systemFolder + '\regsvr32.exe')
    $process = Start-Process -FilePath $registrar -ArgumentList @('/u','/s',('"' + $dll + '"')) -WindowStyle Hidden -Wait -PassThru
    if ($process.ExitCode -ne 0) { throw "Unregistration failed for $architecture. The DLL files were retained so removal can be retried." }
}
# Remove only files owned by this package. Keep anything the user added.
foreach ($architecture in @('x86','x64')) {
    $folder = Join-Path $installRoot $architecture
    $dll = Join-Path $folder 'AhhKeyboard.dll'
    if (Test-Path -LiteralPath $dll) {
        try { Remove-Item -LiteralPath $dll -Force }
        catch { throw "The keyboard is unregistered, but an application still has its DLL open. Sign out, sign back in, and rerun this script. Files remain at $installRoot." }
    }
    if ((Test-Path -LiteralPath $folder) -and @(Get-ChildItem -Force -LiteralPath $folder).Count -eq 0) { [IO.Directory]::Delete($folder, $false) }
}
foreach ($file in @('manifest.json','Uninstall.ps1','README.md','nlohmann-json-LICENSE.MIT')) {
    $path = Join-Path $installRoot $file
    if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path -Force }
}
if (@(Get-ChildItem -Force -LiteralPath $installRoot).Count -eq 0) { [IO.Directory]::Delete($installRoot, $false) }
Write-Output 'Ahh Ethiopic Keyboard was unregistered and its package files were removed.'
