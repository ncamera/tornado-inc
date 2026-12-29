# Run all packaged scenarios in a fresh, isolated profile.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Package,
    [string]$Profiles = (Join-Path ([IO.Path]::GetTempPath()) 'TornadoIncQA'),
    [ValidateSet('1280x720','1920x1080','2560x1080','3840x2160')][string]$Resolution = '1280x720',
    [switch]$Audio,
    [switch]$Divide
)
$ErrorActionPreference = 'Stop'
if ($Audio -and $Divide) { throw 'Run -Audio and -Divide separately.' }
$exe = Get-Item -LiteralPath (Join-Path $Package 'TornadoInc.exe')
$binaries = Join-Path $exe.DirectoryName 'TornadoInc/Binaries/Win64'
if (!(Test-Path -LiteralPath "$binaries/TornadoInc-Win64-Shipping.exe" -PathType Leaf) -or
    (Test-Path -LiteralPath "$binaries/TornadoInc.exe")) {
    throw 'Refusing to launch an unverified or Development package. Rebuild as Shipping.'
}
if ($exe.VersionInfo.ProductName -cne 'Tornado Inc QA v7') {
    throw 'This package needs a different version of the QA launcher. Use the test script from its own revision.'
}
$profilePath = Join-Path ([IO.Path]::GetFullPath($Profiles)) ([guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $profilePath | Out-Null
$mode = if ($Divide) { '-CheckDivide' } elseif ($Audio) { '-CheckAudio' } else { '-Check' }
$launch = @($mode, ('"' + $profilePath + '"'), $Resolution)
$gamePath = (Get-Item -LiteralPath "$binaries/TornadoInc-Win64-Shipping.exe").FullName
function Invoke-OfflineCheck {
    $deadline = [Diagnostics.Stopwatch]::StartNew()
    $process = Start-Process -FilePath $exe.FullName -WorkingDirectory $exe.DirectoryName -WindowStyle Hidden -ArgumentList $launch -PassThru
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
}
function Assert-CaptureSizes([string[]]$Names) {
    foreach ($name in $Names) {
        $frame = Get-Item -LiteralPath (Join-Path $profilePath "Saved/Screenshots/Windows/$name.png")
        if ($frame.Length -lt 1024) { throw "Empty screenshot $name" }
        $reader = [IO.File]::OpenRead($frame.FullName)
        try {
            $header = [byte[]]::new(24)
            if ($reader.Read($header,0,24) -ne 24 -or
                [BitConverter]::ToString($header,0,16) -cne '89-50-4E-47-0D-0A-1A-0A-00-00-00-0D-49-48-44-52') {
                throw "Bad PNG header $name"
            }
            $w = [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($header,16))
            $h = [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($header,20))
            if ("${w}x${h}" -ne $Resolution) { throw "Wrong capture size $name ${w}x${h}" }
        } finally { $reader.Dispose() }
    }
}
Write-Output "QA profile $profilePath"
Invoke-OfflineCheck
if ($Divide) {
    $names = 'town','switched','controls','pause','retry','blackout','victory','expiry','quality','return'
    $expected = @($names | ForEach-Object { "DivideCheck PASS $_" }) + 'DivideCheck complete failures=0'
    $expected = $expected[0..6] + @(
        'DivideCheck passes=4/4 ticksPerPass=21600 partialTicks=0 cars=24 sites=12',
        'DivideCheck bridge passes=4 channelTicks=992',
        'DivideCheck route 0 win=4727 points=8000 latched=1',
        'DivideCheck route 1 win=4652 points=21500 latched=1',
        'DivideCheck route 2 win=6867 points=11000 latched=1',
        'DivideCheck route 3 win=7587 points=11000 latched=1',
        'DivideCheck route 4 win=1725 points=21000 latched=1'
    ) + $expected[7..10]
    $actual = Get-Content -LiteralPath (Join-Path $profilePath 'Saved/DivideCheck.txt')
    if (($actual -join "`n") -cne ($expected -join "`n")) { throw 'Unexpected river checks. Inspect DivideCheck.txt.' }
    $frames = 'RiverTitle','RiverNear','RiverPause','RiverWest','RiverBridge','RiverBlackout',
              'RiverYard','RiverResults','RiverLow','RiverReturn'
    Assert-CaptureSizes $frames
    Write-Output "Passed $($names.Count) river checks and captured $($frames.Count) frames at $Resolution for inspection."
    return
}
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
              'chain expires', 'west sweep cover', 'strapped return', 'fast shape upgrade', 'retry keeps defense',
              'regular departure', 'short contact holds', 'wide cannot topple elevator', 'first pier', 'second pier', 'elevator victory',
              'ordinary route and credit', 'early departure', 'extended chain', 'straps resist wind',
              'fast sweep fails', 'frame rate sweep', 'missed objective', 'workshop clearance', 'cooked surface graphs',
              'workshop intact', 'edge lift', 'fold paused', 'progressive release', 'exposed frame',
              'collapse at altitude', 'return to rubble', 'workshop retry',
              'pier and material contacts', 'stereo material mix', 'clip audio', 'comfort controls', 'comfort escape',
              'feedback retry', 'stable stance view', 'caption clock freeze', 'comfort damage parity',
              'comfort return', 'paired caption and credit', 'relieved support')
if ($Audio) { $expected += 'live audio pause','live stereo stream','live audio retry' }
$expected += 'safe journeys','opposite frontage','southern bypass','fork preview','empty coach detour','simultaneous warnings','committed lane closed','late road closure','gust recovery',
             'threatened stop','boarding interruption','arrival door wind','boarding in district','evacuation pause',
             'evacuation zoom','cellar arrivals','live closure warning','turn and motion comfort','bypass guide','district bypass','guide reset','evacuation reset'
$expected += 'fastener cadence and credit','fastener reinforcement','glancing local pressure','load relief and silence','paired clip warning'
foreach ($end in 'West','East') {
    $expected += 'muted clip flex','loaded clip pause','directional tear','clip zoom and credit'
}
$expected += 'clip retry'
$expected += 'eleven sectional storefronts','bounded storefront rubble','storefront cadence','storefront first lift',
             'storefront tear source','storefront pause','exposed shop joists','full size wall fold',
             'storefront zoom and credit','storefront retry and straps'
$expected += 'cooked storm lighting','pavement spray','mixed shoulder','storm light pause','storm light resume',
             'dry field','wide contact','steer through spray'
$actual = [regex]::Matches($log, 'StormCheck PASS ([^\r\n]+)') | ForEach-Object { $_.Groups[1].Value }
if (($actual -join '|') -cne ($expected -join '|')) { throw "Unexpected checks $actual" }
$frames = 'Ready','Pursuit','MainStreet','Oblique','Aerial','Paused','Results','Impact','GoalMet','Obstruction','Pole',
          'Crossing','Roof','Sweep','Upgrade','Supports','Loss','Cutaway','Intact','Hinge','Hold','Tear','Rafters','Overhead','Debris',
          'Restored','Close','CloseLift','CloseTear','Comfort','CaptionLift','CaptionPause','ComfortAerial','CaptionReward'
$frames += 'Boarding','BusClose','RunToCover','ForkWarning','ShelterRoute','Bypass'
$frames += 'WestClips','WestHinge','WestPeel','EastClips','EastHinge','EastPeel'
foreach ($shop in 'ShopLow','ShopTall') {
    foreach ($view in 'Intact','Lift','Open','Fold','Rubble') { $frames += "$shop$view" }
}
$frames += 'StreetLight','OrbitLeft','OrbitRight','Shoulder','FieldDust','WideSkirt','StormPlan'
$launch[0] = '-CheckResume'
Invoke-OfflineCheck
$result = Get-Content -Raw -LiteralPath (Join-Path $profilePath 'Saved/WindTest.txt')
$extra = $result.Substring($log.Length)
if ($extra -notmatch 'StormCheck PASS comfort relaunch' -or $extra -notmatch 'StormCheck PASS both titles' -or
    $extra -notmatch 'StormCheck complete failures=0' -or $extra -match 'StormCheck FAIL') { throw 'Preferences did not survive relaunch.' }
$frames += 'TitleSettings','WindTitle','WindSettings'
Assert-CaptureSizes $frames
$settings = Get-Content -Raw -LiteralPath (Join-Path $profilePath 'Saved/Config/Windows/GameUserSettings.ini')
if ($settings -notmatch 'Muted=True') { throw 'Mute setting did not persist in QA profile.' }
Write-Output "Passed $($actual.Count + 2) checks and captured $($frames.Count) frames at $Resolution for inspection."
