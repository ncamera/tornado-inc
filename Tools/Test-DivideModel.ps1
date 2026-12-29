#requires -Version 7.0
# Compile the actual district sources without running a renderer or changing a player's profile.
[CmdletBinding()]
param([string]$VisualStudio = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\2022\BuildTools")
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath "$PSScriptRoot/../Source/TornadoInc").Path
$tests = (Resolve-Path -LiteralPath "$PSScriptRoot/Tests").Path
$work = Join-Path ([IO.Path]::GetTempPath()) ('DivideModel-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $work | Out-Null
Push-Location -LiteralPath $work
try {
    & "$VisualStudio/Common7/Tools/Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
    Set-Location -LiteralPath $work
    $sources = @("$root/DivideRun.cpp", "$root/DivideDamage.cpp", "$root/DivideTraffic.cpp",
                 "$tests/DivideModelTests.cpp", "$tests/DivideTrafficTests.cpp")
    & cl.exe /nologo /std:c++20 /O2 /W4 /WX /EHsc /permissive- /utf-8 "/I$root" @sources "/Fe:$work/DivideModel.exe"
    if ($LASTEXITCODE) { throw 'Model test compilation failed' }
    & "$work/DivideModel.exe"
    if ($LASTEXITCODE) { throw 'Model scenarios failed' }
} finally {
    Pop-Location
}
