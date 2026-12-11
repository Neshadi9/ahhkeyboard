[CmdletBinding()]
param(
    [string] $Compiler = 'ISCC.exe'
)
$ErrorActionPreference = 'Stop'
$project = Split-Path -Parent $PSScriptRoot
$package = Join-Path $project 'dist\AhhKeyboard'
$manifest = Get-Content -LiteralPath (Join-Path $package 'manifest.json') -Raw | ConvertFrom-Json
if ($manifest.service -ne '{43DE28C4-96BB-44F6-87BD-C98298C29EE7}' -or $manifest.version -notmatch '^\d+\.\d+\.\d+$') {
    throw 'The native package identity or version is invalid.'
}
$machines = @{x64 = 0x8664; x86 = 0x014c}
foreach ($architecture in @('x64', 'x86')) {
    $relative = $architecture + '\AhhKeyboard.dll'
    $dll = Get-Item -LiteralPath (Join-Path $package $relative)
    if ((Get-FileHash -LiteralPath $dll.FullName).Hash -ne $manifest.sha256.$relative) {
        throw "Package hash mismatch: $relative"
    }
    if ($dll.VersionInfo.ProductVersion -ne $manifest.version) {
        throw "Package version mismatch: $relative"
    }
    $reader = [IO.BinaryReader]::new($dll.OpenRead())
    try {
        if ($reader.ReadUInt16() -ne 0x5a4d) { throw "Missing DOS header: $relative" }
        $reader.BaseStream.Position = 0x3c
        $reader.BaseStream.Position = $reader.ReadUInt32()
        if ($reader.ReadUInt32() -ne 0x00004550 -or $reader.ReadUInt16() -ne $machines[$architecture]) {
            throw "Unexpected PE architecture: $relative"
        }
    } finally {
        $reader.Dispose()
    }
}
$output = Join-Path $project 'dist\release'
New-Item -ItemType Directory -Path $output -Force | Out-Null
& $Compiler "/DAhhVersion=$($manifest.version)" "/O$output" (Join-Path $project 'windows-tsf\package\setup.iss')
if ($LASTEXITCODE -ne 0) { throw "Installer compilation failed (exit $LASTEXITCODE)." }
$name = "AhhEthiopicKeyboard-Setup-$($manifest.version)-x64.exe"
$installer = Join-Path $output $name
$hash = (Get-FileHash -LiteralPath $installer -Algorithm SHA256).Hash.ToLowerInvariant()
"$hash  $name" | Set-Content -LiteralPath (Join-Path $output 'SHA256SUMS.txt') -Encoding Ascii
Write-Output "Installer: $installer"
