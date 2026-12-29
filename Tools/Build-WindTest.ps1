[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$EngineRoot,
    [Parameter(Mandatory)][string]$Archive
)
$ErrorActionPreference = 'Stop'
$project = (Resolve-Path (Join-Path $PSScriptRoot '../TornadoInc.uproject')).Path
$root = (Resolve-Path -LiteralPath $EngineRoot).Path
$build = Get-Content -Raw -LiteralPath "$root/Engine/Build/Build.version" | ConvertFrom-Json
if ("$($build.MajorVersion).$($build.MinorVersion).$($build.PatchVersion)" -ne '5.9.0') {
    throw 'Use the pinned UE 5.9.0 installation for P01.'
}
$dest = [IO.Path]::GetFullPath($Archive)
if (Test-Path -LiteralPath $dest) { throw 'Use a fresh staging directory.' }
& "$root/Engine/Build/BatchFiles/Build.bat" TornadoIncEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=6 -NoUBA
if ($LASTEXITCODE) { throw 'Editor build failed' }
& "$root/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$project" -utf8output -unattended -platform=Win64 -clientconfig=Shipping -build -ubtargs=-NoUBA -cook -map=/Engine/Maps/Entry -stage -pak -iostore -archive "-archivedirectory=$dest" -nop4 -NoCompileEditor -NoCodeSign -NoDebugInfo -unversionedcookedcontent -NoBootstrapExe
if ($LASTEXITCODE) { throw 'Windows package failed' }
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /optimize+ "/out:$dest\Windows\TornadoInc.exe" "$PSScriptRoot\CheckpointLauncher.cs"
if ($LASTEXITCODE) { throw 'Checkpoint launcher build failed' }
& "$PSScriptRoot/Test-WindTest.ps1" -Package "$dest/Windows"
