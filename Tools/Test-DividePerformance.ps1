#requires -Version 7.0
# Run the uncaptured bridge circuit in a disposable Shipping profile.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Package,
    [string]$Profiles = (Join-Path ([IO.Path]::GetTempPath()) 'TornadoIncQA'),
    [ValidateSet('1920x1080','3840x2160')][string]$BenchmarkResolution = '1920x1080'
)
$ErrorActionPreference = 'Stop'
$BenchmarkResolution = $BenchmarkResolution.ToLowerInvariant()

function Invoke-DivideBenchmark {
    $exe = Get-Item -LiteralPath (Join-Path $Package 'TornadoInc.exe')
    $binaries = Join-Path $exe.DirectoryName 'TornadoInc/Binaries/Win64'
    if (!(Test-Path -LiteralPath "$binaries/TornadoInc-Win64-Shipping.exe" -PathType Leaf) -or
        (Test-Path -LiteralPath "$binaries/TornadoInc.exe") -or $exe.VersionInfo.ProductName -cne 'Tornado Inc QA v7') {
        throw 'A verified Shipping package with the Tornado Inc QA v7 launcher is required.'
    }
    $gamePath = (Get-Item -LiteralPath "$binaries/TornadoInc-Win64-Shipping.exe").FullName
    $profilePath = Join-Path ([IO.Path]::GetFullPath($Profiles)) ([guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $profilePath | Out-Null
    Write-Host "QA profile $profilePath"
    $launch = @('-CompareDivide', ('"' + $profilePath + '"'), $BenchmarkResolution)
    $deadline = [Diagnostics.Stopwatch]::StartNew()
    $process = Start-Process -FilePath $exe.FullName -WorkingDirectory $exe.DirectoryName -WindowStyle Hidden -ArgumentList $launch -PassThru
    # A player may already be running the same checkpoint. Sample only this launch.
    $samples = 0
    $endpointSeen = $false
    while (!$process.WaitForExit(200)) {
        if ($deadline.Elapsed.TotalSeconds -ge 480) { throw "Timeout. Inspect QA process $($process.Id) and its log." }
        $games = @(Get-Process -Name TornadoInc-Win64-Shipping -ErrorAction SilentlyContinue |
            Where-Object { $_.Path -eq $gamePath -and $_.Parent.Id -eq $process.Id })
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
    Write-Host "No game endpoints in $samples TCP/UDP samples."
    Join-Path $profilePath 'Saved'
}

function Measure-DivideTimes([double[]]$Times) {
    if (!$Times.Length) { return @{ MedianMs = $null; P95Ms = $null; WorstMs = $null } }
    [Array]::Sort($Times)
    $n = $Times.Length
    $middle = $n -shr 1
    $median = if ($n % 2) { $Times[$middle] } else { ($Times[$middle-1] + $Times[$middle]) / 2 }
    @{
        MedianMs = [Math]::Round($median, 3)
        P95Ms = [Math]::Round($Times[[Math]::Ceiling(.95 * $n) - 1], 3)
        WorstMs = [Math]::Round($Times[-1], 3)
    }
}

function Read-DivideFrames([string[]]$Lines) {
    if ($Lines[0] -cne 'Trial,Mode,Frame,Tick,Milliseconds,MemoryMiB' -or $Lines.Count -ne 1 + 6 * 1140) {
        throw 'Expected six complete 1,140-frame trials in DivideFrames.csv.'
    }
    $culture = [cultureinfo]::InvariantCulture
    foreach ($trial in 1..6) {
        $mode = if ($trial % 2) { 'High' } else { 'Low' }
        $frame = 0
        foreach ($window in $windows) {
            for ($tick = $window.Start + 2; $tick -le $window.End; $tick += 2) {
                $frame++
                $fields = $Lines[($trial - 1) * 1140 + $frame].Split(',')
                if ($fields.Count -ne 6 -or $fields[0] -cne "$trial" -or $fields[1] -cne $mode -or
                    $fields[2] -cne "$frame" -or $fields[3] -cne "$tick") {
                    throw "Unexpected trial, preset, frame or tick at trial $trial frame $frame."
                }
                $ms = [double]::Parse($fields[4], [Globalization.NumberStyles]::Float, $culture)
                $memory = [double]::Parse($fields[5], [Globalization.NumberStyles]::Float, $culture)
                if (![double]::IsFinite($ms) -or $ms -le 0 -or ![double]::IsFinite($memory) -or $memory -le 0) {
                    throw "Invalid duration or memory at trial $trial frame $frame."
                }
                [pscustomobject]@{ Mode = $mode; Trial = $trial; Tick = $tick; Ms = $ms; MiB = $memory }
            }
        }
    }
}

function Measure-DivideFrames([string]$Mode, [string]$Trial, [object[]]$Frames) {
    [double[]]$times = $Frames.Ms
    $stats = Measure-DivideTimes $times
    [pscustomobject]@{
        Mode = $Mode
        Trial = $Trial
        Frames = $times.Length
        DurationMs = [Math]::Round(($times | Measure-Object -Sum).Sum, 3)
        MedianMs = $stats.MedianMs
        P95Ms = $stats.P95Ms
        WorstMs = $stats.WorstMs
        Hitches = $times.Where({ $_ -gt 33.33 }).Count
        PeakMiB = ($Frames | Measure-Object MiB -Maximum).Maximum
    }
}

# Arrival is when a delayed reading became available, not a simulation tick.
function Read-DivideTimings([string[]]$Lines, [object[]]$Results) {
    if ($Lines[0] -cne 'Trial,Mode,ArrivalFrame,Stream,Sequence,Milliseconds,Disjoint') {
        throw 'Unexpected DivideTiming.csv header.'
    }
    $groups = @{}
    foreach ($trial in 1..6) {
        foreach ($stream in 'Game','Render','GPU') {
            $groups["$trial$stream"] = @{
                Count = 0
                LastArrival = 0
                Arrivals = 0
                Disjoint = 0
                Valid = [Collections.Generic.List[double]]::new()
            }
        }
    }
    $previousTrial = 0
    $previousFrame = 0
    for ($i = 1; $i -lt $Lines.Count; $i++) {
        $fields = $Lines[$i].Split(',')
        if ($fields.Count -ne 7 -or $fields[0] -notmatch '^[1-6]$' -or $fields[2] -notmatch '^[1-9][0-9]*$' -or
            $fields[3] -cnotin 'Game','Render','GPU' -or $fields[6] -notmatch '^[01]$') {
            throw "Invalid timing fields at sample $i."
        }
        $trial = [int]$fields[0]
        $mode = if ($trial % 2) { 'High' } else { 'Low' }
        $arrival = [int]$fields[2]
        $stream = $fields[3]
        $g = $groups["$trial$stream"]
        $g.Count++
        if ($fields[1] -cne $mode -or $trial -lt $previousTrial -or $arrival -gt 1140 -or
            ($trial -eq $previousTrial -and $arrival -lt $previousFrame) -or $fields[4] -cne "$($g.Count)" -or
            ($stream -cne 'GPU' -and ($arrival -ne $g.Count -or $fields[6] -ne '0'))) {
            throw "Unexpected timer order, mode or disjoint flag at sample $i."
        }
        $previousTrial = $trial
        $previousFrame = $arrival
        if ($arrival -ne $g.LastArrival) { $g.Arrivals++ }
        $g.LastArrival = $arrival
        $g.Disjoint += [int]$fields[6]
        if ($fields[5].Length) {
            $ms = [double]::Parse($fields[5], [Globalization.NumberStyles]::Float, [cultureinfo]::InvariantCulture)
            if (![double]::IsFinite($ms) -or $ms -le 0) { throw "Invalid timing duration at sample $i." }
            $g.Valid.Add($ms)
        }
    }
    foreach ($row in $Results) {
        $trials = if ($row.Trial -ne 'All') { $row.Trial } elseif ($row.Mode -eq 'High') { 1,3,5 } else { 2,4,6 }
        foreach ($stream in 'Game','Render','GPU') {
            $runs = @(foreach ($trial in $trials) { $groups["$trial$stream"] })
            $count = $arrivals = $disjoint = 0
            foreach ($run in $runs) {
                if ($stream -ne 'GPU' -and $run.Count -ne 1140) { throw "Incomplete $stream timing stream." }
                $count += $run.Count
                $arrivals += $run.Arrivals
                $disjoint += $run.Disjoint
            }
            [double[]]$valid = @(foreach ($run in $runs) { $run.Valid })
            $stats = Measure-DivideTimes $valid
            $status = if (!$valid.Length) { 'Unavailable' } elseif ($disjoint) { 'Discontinuous' }
                elseif ($valid.Length -lt $count) { 'Partial' } elseif ($count -ne $row.Frames) { 'Count differs' }
                else { 'Available' }
            [pscustomobject]@{
                Mode = $row.Mode
                Trial = $row.Trial
                Stream = $stream
                Status = $status
                WallFrames = $row.Frames
                FramesWithoutArrival = $row.Frames - $arrivals
                Observations = $count
                Valid = $valid.Length
                MissingValues = $count - $valid.Length
                DisjointEvents = $disjoint
                MedianMs = $stats.MedianMs
                P95Ms = $stats.P95Ms
                WorstMs = $stats.WorstMs
            }
        }
    }
}

function Read-DivideBenchmark([string]$Saved) {
    $log = @(Get-Content -LiteralPath (Join-Path $Saved 'DivideBenchmark.txt'))
    if ($log[0] -cne "Output $BenchmarkResolution screenPercentage=100 vsync=0 maxFPS=0" -or
        $log[-1] -cne 'DivideBenchmark complete failures=0' -or $log -match '^DivideBenchmark FAIL' -or
        @($log -match '^DivideBenchmark complete').Count -ne 1) {
        throw 'Unexpected benchmark settings or failed replay. Inspect DivideBenchmark.txt.'
    }
    $trials = @($log -cmatch '^Trial ')
    if ($trials.Count -ne 6) { throw 'Expected six trial reports.' }
    foreach ($trial in 1..6) {
        $mode = if ($trial % 2) { 'High' } else { 'Low' }
        if ($trials[$trial - 1] -cnotmatch "^Trial $trial $mode frames=1140 (west=([0-9]+) east=([0-9]+) score=([1-9][0-9]*))$") {
            throw "Invalid replay report for trial $trial."
        }
        $west = [int]$Matches[2]
        $east = [int]$Matches[3]
        if ($trial -eq 1) { $reference = $Matches[1] }
        if ($west -le 3000 -or $west -gt 4320 -or $east -le 4920 -or $east -gt 5400 -or
            $east - $west -gt 19 * 120 -or $Matches[1] -cne $reference) {
            throw "Power transfer or score changed in trial $trial."
        }
    }
    $screens = Join-Path $Saved 'Screenshots'
    if ((Test-Path -LiteralPath $screens) -and (Get-ChildItem -LiteralPath $screens -Recurse -File)) {
        throw 'Screenshots found in an uncaptured benchmark.'
    }
    # Report end-of-frame ticks. Two 120 Hz steps advance each measured frame.
    $windows = @(
        @{ Start = 240; End = 720 }
        @{ Start = 3000; End = 4320 }
        @{ Start = 4920; End = 5400 }
    )
    $frames = Read-DivideFrames (Get-Content -LiteralPath (Join-Path $Saved 'DivideFrames.csv'))
    $results = foreach ($mode in 'High','Low') {
        $subset = $frames.Where({ $_.Mode -eq $mode })
        foreach ($trial in ($subset.Trial | Select-Object -Unique)) {
            Measure-DivideFrames $mode $trial $subset.Where({ $_.Trial -eq $trial })
        }
        Measure-DivideFrames $mode 'All' $subset
    }
    $segments = foreach ($mode in 'High','Low') {
        foreach ($window in $windows) {
            $subset = $frames.Where({ $_.Mode -eq $mode -and $_.Tick -gt $window.Start -and $_.Tick -le $window.End })
            $row = Measure-DivideFrames $mode 'All' $subset
            $row | Select-Object @{Name='FirstTick'; Expression={$window.Start + 2}},
                @{Name='LastTick'; Expression={$window.End}}, *
        }
    }
    $timings = Read-DivideTimings (Get-Content -LiteralPath (Join-Path $Saved 'DivideTiming.csv')) $results
    $os = Get-CimInstance -ClassName Win32_OperatingSystem -Property Caption,Version
    [ordered]@{
        OS = "$($os.Caption) $($os.Version)"
        CPU = @(Get-CimInstance -ClassName Win32_Processor -Property Name | ForEach-Object { $_.Name.Trim() })
        Adapters = @(Get-CimInstance -ClassName Win32_VideoController -Property Name,DriverVersion | Select-Object Name,DriverVersion)
        Output = $BenchmarkResolution
        Conditions = $log[0]
        Route = $reference
        RenderDevice = @($log -cmatch '^(RHI|GPU|Driver)=')
        Method = 'Uncaptured 60 Hz game timeline. Each trial measures 2–6, 25–36 and 41–45 seconds. P95 uses nearest rank. Hitches exceed 33.33 ms. Mode and window summaries pool wall intervals across three trials. Process memory is sampled every 20 frames starting with frame one. PeakMiB is the largest sampled value.'
        Results = $results
        Windows = $segments
        TimingMethod = 'Latest Game and Render readings can lag or repeat. Delayed GPU observations can arrive together and cross window boundaries. Arrival gaps and disjoint events do not identify lost frames. Empty readings are excluded. Streams are independent and must not be summed.'
        Timings = $timings
    }
}

$benchmark = Invoke-DivideBenchmark
$report = Read-DivideBenchmark $benchmark | ConvertTo-Json -Depth 5
$report | Set-Content -LiteralPath (Join-Path $benchmark 'DivideSummary.json') -Encoding utf8NoBOM
Write-Output $report
