# Run all packaged scenarios in a fresh, isolated profile.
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
$gamePath = (Get-Item -LiteralPath "$binaries/TornadoInc-Win64-Shipping.exe").FullName
$deadline = [Diagnostics.Stopwatch]::StartNew()
$process = Start-Process -FilePath $exe.FullName -WorkingDirectory $exe.DirectoryName -WindowStyle Hidden -ArgumentList $launch -PassThru
Write-Output "QA profile $profilePath"
# Check the game in this package, including its launcher. Keep network information
# about unrelated processes out of the report. Do not change Windows firewall rules.
$samples = 0
$endpointSeen = $false
while (!$process.WaitForExit(200)) {
    if ($deadline.Elapsed.TotalSeconds -ge 120) { throw "Timeout. Inspect QA process $($process.Id) and its log." }
    $games = @(Get-Process -Name TornadoInc-Win64-Shipping -ErrorAction SilentlyContinue |
        Where-Object { $_.Path -eq $gamePath -and $_.StartTime -ge $process.StartTime })
    if (!$games.Count) { continue }
    $ids = @($process.Id) + $games.Id
    $rows = & "$env:SystemRoot/System32/netstat.exe" -ano
    if ($LASTEXITCODE -ne 0) { throw 'Network endpoint check failed.' }
    foreach ($line in $rows) {
        if ($line -match '^\s*(TCP|UDP)\s+\S+\s+.+?\s+(\d+)\s*$' -and $ids -contains [int]$Matches[2]) {
            $endpointSeen = $true
        }
    }
    $samples++
}
if ($process.ExitCode -ne 0) { throw "Game exit code $($process.ExitCode)" }
if (!$samples -or $endpointSeen) { throw "Offline verification failed. Samples $samples, endpoint seen $endpointSeen." }
Write-Output "No game endpoints in $samples TCP/UDP samples."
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
              'fast sweep fails', 'frame rate sweep', 'missed objective', 'cooked surface graphs',
              'workshop intact', 'edge lift', 'fold paused', 'progressive release', 'exposed frame',
              'collapse at altitude', 'return to rubble', 'workshop retry')
$actual = [regex]::Matches($log, 'StormCheck PASS ([^\r\n]+)') | ForEach-Object { $_.Groups[1].Value }
if (($actual -join '|') -cne ($expected -join '|')) { throw "Unexpected checks $actual" }
$frames = 'Ready','Pursuit','MainStreet','Oblique','Aerial','Paused','Results','Impact','GoalMet','Obstruction','Pole',
          'Crossing','Roof','Sweep','Upgrade','Supports','Loss','Intact','Hinge','Hold','Tear','Rafters','Overhead','Debris',
          'Restored','Close','CloseLift','CloseTear'
foreach ($name in $frames) {
    $frame = Get-Item -LiteralPath (Join-Path $profilePath "Saved/Screenshots/Windows/$name.png")
    if ($frame.Length -lt 1024) { throw "Empty screenshot $name" }
}
$settings = Get-Content -Raw -LiteralPath (Join-Path $profilePath 'Saved/Config/Windows/GameUserSettings.ini')
if ($settings -notmatch 'Muted=True') { throw 'Mute setting did not persist in QA profile.' }
Write-Output "Passed $($actual.Count) checks and captured $($frames.Count) frames for inspection."
