[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$project = Split-Path -Parent $PSScriptRoot
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) { throw 'Visual Studio Build Tools with Desktop development with C++ is required.' }
$installation = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -format json | ConvertFrom-Json
if (-not $installation) { throw 'The MSVC x64/x86 toolset was not found.' }
$installation = @($installation)[0]
$cmakeBin = Join-Path $installation.installationPath 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin'
$cmake = Join-Path $cmakeBin 'cmake.exe'
$ctest = Join-Path $cmakeBin 'ctest.exe'
if (-not (Test-Path -LiteralPath $cmake)) { throw 'Install the C++ CMake tools component in Visual Studio Installer.' }
switch ([int]$installation.installationVersion.Split('.')[0]) {
    18 { $generator = 'Visual Studio 18 2026' }
    17 { $generator = 'Visual Studio 17 2022' }
    default { throw 'Use Visual Studio 2022 or 2026 for this build script.' }
}
$targets = @(@{ Platform = 'x64'; Folder = 'msvc-x64'; Package = 'x64' }, @{ Platform = 'Win32'; Folder = 'msvc-win32'; Package = 'x86' })
foreach ($target in $targets) {
    $build = Join-Path $project ('build\' + $target.Folder)
    & $cmake -S $project -B $build -G $generator -A $target.Platform -DAHH_BUILD_TSF=ON -DBUILD_TESTING=ON
    if ($LASTEXITCODE -ne 0) { throw "Configure failed: $($target.Platform)" }
    & $cmake --build $build --config Release --parallel 2
    if ($LASTEXITCODE -ne 0) { throw "Build failed: $($target.Platform)" }
    & $ctest --test-dir $build -C Release --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw "Tests failed: $($target.Platform)" }
}
$package = Join-Path $project 'dist\AhhKeyboard'
$hashes = @{}
foreach ($target in $targets) {
    $relative = $target.Package + '\AhhKeyboard.dll'
    $destination = Join-Path $package $relative
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $destination) | Out-Null
    Copy-Item -LiteralPath (Join-Path $project ('build\' + $target.Folder + '\windows-tsf\Release\AhhKeyboard.dll')) -Destination $destination -Force
    $hashes[$relative] = (Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash
}
foreach ($file in @('Install.ps1','Uninstall.ps1','README.md')) {
    Copy-Item -LiteralPath (Join-Path $project ('windows-tsf\package\' + $file)) -Destination (Join-Path $package $file) -Force
}
Copy-Item -LiteralPath (Join-Path $project 'third_party\nlohmann\LICENSE.MIT') -Destination (Join-Path $package 'nlohmann-json-LICENSE.MIT') -Force
@{ service = '{43DE28C4-96BB-44F6-87BD-C98298C29EE7}'; version = '0.3.0'; sha256 = $hashes } |
    ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $package 'manifest.json') -Encoding UTF8
Write-Output "Both architectures passed. Installation package: $package"
Write-Output 'The keyboard has not been installed. See the package README for installation and removal.'
