# Run the packaged P01 scenario in a fresh, isolated profile.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Package,
    [string]$Profiles = (Join-Path ([IO.Path]::GetTempPath()) 'TornadoIncQA'),
    [switch]$Audio
)
$ErrorActionPreference = 'Stop'
$exe = Get-Item -LiteralPath (Join-Path $Package 'TornadoInc.exe')
$binaries = Join-Path $exe.DirectoryName 'TornadoInc/Binaries/Win64'
if (!(Test-Path -LiteralPath "$binaries/TornadoInc-Win64-Shipping.exe" -PathType Leaf) -or
    (Test-Path -LiteralPath "$binaries/TornadoInc.exe")) {
    throw 'Refusing to launch an unverified or Development package. Rebuild as Shipping.'
}
$profilePath = Join-Path ([IO.Path]::GetFullPath($Profiles)) ([guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $profilePath | Out-Null
$mode = if ($Audio) { '-CheckAudio' } else { '-Check' }
$launch = @($mode, ('"' + $profilePath + '"'))
$process = Start-Process -FilePath $exe.FullName -WorkingDirectory $exe.DirectoryName -WindowStyle Hidden -ArgumentList $launch -PassThru
Write-Output "QA profile $profilePath"
if (!$process.WaitForExit(120000)) { throw "Timeout. Inspect QA process $($process.Id) and its log." }
if ($process.ExitCode -ne 0) { throw "Game exit code $($process.ExitCode)" }
$log = Get-Content -Raw -LiteralPath (Join-Path $profilePath 'Saved/WindTest.txt')
if ($log -match 'StormCheck FAIL' -or $log -notmatch 'StormCheck complete failures=0' -or
    $log -notmatch 'StormCheck muted=1') { throw 'Game verification failed. Inspect WindTest.txt.' }

$expected = @('street and ready state', 'enter, forward and wheel input',
              'miss stays intact', 'first credit', 'turn, zoom and clock',
              'miss stays intact', 'first credit', 'turn, zoom and clock',
              'pause', 'resume input', 'expiry', 'restart', 'debris cannot score twice', 'restart',
              'challenge route', 'aerial pause', 'aerial expiry', 'aerial retry',
              'escape input', 'retry input', 'second pause',
              'select Crossing', 'shape and crawl', 'wide pressure', 'sweep victory and chain',
              'chain expires', 'shelter detour', 'strapped return', 'fast shape upgrade', 'retry keeps defense',
              'regular departure', 'short contact holds', 'wide cannot topple elevator', 'first pier', 'second pier', 'elevator victory',
              'ordinary route and credit', 'early departure', 'extended chain', 'straps resist wind',
              'fast sweep fails', 'frame rate sweep', 'missed objective')
$actual = [regex]::Matches($log, 'StormCheck PASS ([^\r\n]+)') | ForEach-Object { $_.Groups[1].Value }
if (($actual -join '|') -cne ($expected -join '|')) { throw "Unexpected checks $actual" }
$frames = 'Ready','Pursuit','MainStreet','Oblique','Aerial','Paused','Results','Impact','GoalMet','Obstruction','Pole',
          'Crossing','Roof','Sweep','Upgrade','Supports','Loss'
foreach ($name in $frames) {
    $frame = Get-Item -LiteralPath (Join-Path $profilePath "Saved/Screenshots/Windows/$name.png")
    if ($frame.Length -lt 1024) { throw "Empty screenshot $name" }
}
$settings = Get-Content -Raw -LiteralPath (Join-Path $profilePath 'Saved/Config/Windows/GameUserSettings.ini')
if ($settings -notmatch 'Muted=True') { throw 'Mute setting did not persist in QA profile.' }
Write-Output "Passed $($actual.Count) checks and captured $($frames.Count) frames for inspection."
