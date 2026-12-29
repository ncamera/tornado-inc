#requires -Version 7.0
# Check real-time debris first, then compare six uncaptured runs in one process.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Package,
    [string]$Profiles = (Join-Path ([IO.Path]::GetTempPath()) 'TornadoIncQA'),
    [ValidateSet('1920x1080','3840x2160')][string]$BenchmarkResolution = '1920x1080',
    [switch]$FunctionalOnly
)
$ErrorActionPreference = 'Stop'

function Invoke-StormReplay([string]$Mode, [int]$Timeout) {
    $profilePath = Join-Path ([IO.Path]::GetFullPath($Profiles)) ([guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $profilePath | Out-Null
    Write-Host "QA profile $profilePath"
    $size = if ($Mode -ceq '-ComparePhysics') { $BenchmarkResolution } else { '1920x1080' }
    $launch = @($Mode, ('"' + $profilePath + '"'), $size)
    $deadline = [Diagnostics.Stopwatch]::StartNew()
    $process = Start-Process -FilePath $exe.FullName -WorkingDirectory $exe.DirectoryName -WindowStyle Hidden -ArgumentList $launch -PassThru
    # Sample only the new launcher and its own Shipping child. A player can keep
    # an existing window open, including a second instance of this package.
    $samples = 0
    $endpointSeen = $false
    while (!$process.WaitForExit(200)) {
        if ($deadline.Elapsed.TotalSeconds -ge $Timeout) { throw "Timeout. Inspect QA process $($process.Id) and its log." }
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
    $saved = Join-Path $profilePath 'Saved'
    $log = @(Get-Content -LiteralPath (Join-Path $saved 'Physics.txt') | Where-Object { $_.Trim().Length })
    if (!$log[0].StartsWith("Output $size screenPercentage=100 ")) {
        throw "Expected native $size output. Inspect Physics.txt."
    }
    if ($log[-1] -cne 'PhysicsCheck complete failures=0' -or $log -match '^PhysicsCheck FAIL' -or
        @($log -match '^PhysicsCheck complete').Count -ne 1) {
        throw "$Mode did not pass. Inspect Physics.txt."
    }
    if ($Mode -ceq '-CheckPhysics' -and
        ($log -cnotcontains 'PhysicsCheck PASS standing shop collision' -or
         $log -cnotcontains 'PhysicsCheck PASS cleared shop passage')) {
        throw 'Missing standing or cleared shop collision evidence in Physics.txt.'
    }
    return $saved
}

function Test-StormCaptures([string]$Saved) {
    foreach ($name in 'PhysicsLift','PhysicsAir','PhysicsPause','PhysicsRubble') {
        $file = Get-Item -LiteralPath (Join-Path $Saved "Screenshots/Windows/$name.png")
        if ($file.Length -lt 1024) { throw "Empty screenshot $name" }
        $reader = [IO.BinaryReader]::new($file.OpenRead())
        try { $bytes = $reader.ReadBytes(24) } finally { $reader.Dispose() }
        # PNG signature, IHDR and big-endian dimensions of 1920 x 1080.
        if ([BitConverter]::ToString($bytes) -cne '89-50-4E-47-0D-0A-1A-0A-00-00-00-0D-49-48-44-52-00-00-07-80-00-00-04-38') {
            throw "Invalid 1080p screenshot $name"
        }
    }
}

function Measure-StormDistribution([double[]]$Times) {
    if (!$Times.Length) { return @{ MedianMs = $null; P95Ms = $null; WorstMs = $null } }
    [Array]::Sort($times)
    $n = $times.Length
    $middle = $n -shr 1
    $median = if ($n % 2) { $times[$middle] } else { ($times[$middle-1] + $times[$middle]) / 2 }
    return @{
        MedianMs = [Math]::Round($median, 3)
        P95Ms = [Math]::Round($times[[Math]::Ceiling(.95 * $n) - 1], 3)
        WorstMs = [Math]::Round($times[-1], 3)
    }
}

function Measure-StormFrames([string]$Mode, [string]$Trial, [object[]]$Runs) {
    # Pool individual frames for the mode summary. Body counts are gauges.
    # Only cumulative contact and wind counters add across trials.
    [double[]]$times = foreach ($run in $Runs) { $run.Times }
    $stats = Measure-StormDistribution $times
    $result = [ordered]@{
        Mode = $Mode
        Trial = $Trial
        Frames = $times.Length
        DurationMs = [Math]::Round(($Runs | Measure-Object DurationMs -Sum).Sum, 3)
        MedianMs = $stats.MedianMs
        P95Ms = $stats.P95Ms
        WorstMs = $stats.WorstMs
        Hitches = $times.Where({ $_ -gt 33.33 }).Count
        PeakMiB = ($Runs | Measure-Object PeakMiB -Maximum).Maximum
        PeakAwake = ($Runs | Measure-Object PeakAwake -Maximum).Maximum
    }
    foreach ($key in 'Steel','Timber','Awake') {
        $result[$key] = ($Runs.Last | Measure-Object -Property $key -Maximum).Maximum
    }
    foreach ($key in 'MetalHits','WoodHits','FloorHits','WallHits','WindSamples') {
        $result[$key] = ($Runs.Last | Measure-Object -Property $key -Sum).Sum
    }
    [pscustomobject]$result
}

function Read-StormTimings([string[]]$Lines, [object[]]$Results) {
    if ($Lines[0] -cne 'Trial,Mode,ArrivalFrame,Stream,Sequence,Milliseconds,Disjoint') {
        throw 'Unexpected PhysicsTiming.csv header.'
    }
    $groups = @{}
    foreach ($trial in $Results) {
        if ($trial.Trial -eq 'All') { continue }
        foreach ($stream in 'Game','Render','GPU') {
            $groups["$($trial.Mode)$($trial.Trial)$stream"] = @{
                Frames = $trial.Frames
                LastArrival = 0
                Count = 0
                Gaps = 0
                Valid = [Collections.Generic.List[double]]::new()
            }
        }
    }
    for ($i = 1; $i -lt $Lines.Count; $i++) {
        $fields = $Lines[$i].Split(',')
        if ($fields.Count -ne 7 -or $fields[0] -notmatch '^[123]$' -or $fields[1] -cnotin 'Physics','Analytic' -or
            $fields[2] -notmatch '^[1-9][0-9]*$' -or $fields[3] -cnotin 'Game','Render','GPU' -or
            $fields[4] -notmatch '^[1-9][0-9]*$' -or $fields[6] -notmatch '^[01]$') {
            throw "Invalid timing fields at sample $i."
        }
        $g = $groups[$fields[1] + $fields[0] + $fields[3]]
        $arrival = [int]$fields[2]
        $g.Count++
        if ($arrival -gt $g.Frames -or $arrival -lt $g.LastArrival -or [int]$fields[4] -ne $g.Count -or
            ($fields[3] -cne 'GPU' -and ($arrival -ne $g.Count -or $fields[6] -ne '0'))) {
            throw "Invalid timing sequence at sample $i."
        }
        $g.LastArrival = $arrival
        $g.Gaps += [int]$fields[6]
        if ($fields[5].Length) {
            $ms = [double]::Parse($fields[5], [Globalization.NumberStyles]::Float, [cultureinfo]::InvariantCulture)
            if (![double]::IsFinite($ms) -or $ms -le 0) { throw "Invalid duration at timing sample $i." }
            $g.Valid.Add($ms)
        }
    }
    foreach ($row in $Results) {
        $trials = if ($row.Trial -eq 'All') { 1..3 } else { $row.Trial }
        foreach ($stream in 'Game','Render','GPU') {
            $runs = @(foreach ($trial in $trials) { $groups["$($row.Mode)$trial$stream"] })
            $observations = 0
            $gaps = 0
            $uneven = $false
            foreach ($run in $runs) {
                $observations += $run.Count
                $gaps += $run.Gaps
                $uneven = $uneven -or $run.Count -ne $run.Frames
            }
            [double[]]$valid = @(foreach ($run in $runs) { $run.Valid })
            $stats = Measure-StormDistribution $valid
            $status = if (!$valid.Length) { 'Unavailable' } elseif ($gaps) { 'Discontinuous' }
                elseif ($valid.Length -lt $observations) { 'Partial' } elseif ($uneven) { 'Count differs' } else { 'Available' }
            [pscustomobject]@{
                Mode = $row.Mode
                Trial = $row.Trial
                Stream = $stream
                Status = $status
                WallFrames = $row.Frames
                Observations = $observations
                Valid = $valid.Length
                DisjointEvents = $gaps
                MedianMs = $stats.MedianMs
                P95Ms = $stats.P95Ms
                WorstMs = $stats.WorstMs
            }
        }
    }
}

function Read-StormTrials([string[]]$Lines) {
    $header = 'Trial,Mode,Frame,DeltaMs,MemoryMiB,Steel,Timber,Awake,MetalHits,WoodHits,FloorHits,WallHits,WindSamples,InvalidPoses,Score'
    if ($Lines[0] -cne $header) { throw 'Unexpected Physics.csv header.' }
    $columns = $header.Split(',')
    $groups = @{}
    # The game emits unquoted numbers using a decimal point regardless of locale.
    for ($i = 1; $i -lt $Lines.Count; $i++) {
        $fields = $Lines[$i].Split(',')
        if ($fields.Count -ne $columns.Count -or $fields[0] -notmatch '^[123]$' -or $fields[1] -cnotin 'Physics','Analytic') {
            throw "Invalid trial or column count at sample $i."
        }
        $key = $fields[1] + $fields[0]
        if (!$groups.ContainsKey($key)) {
            $groups[$key] = [pscustomobject]@{
                Times = [Collections.Generic.List[double]]::new()
                DurationMs = 0.0
                PeakMiB = 0.0
                PeakAwake = 0
                Last = $null
            }
        }
        $run = $groups[$key]
        $sample = @{}
        for ($j = 2; $j -lt $columns.Count; $j++) {
            $name = $columns[$j]
            if ($j -in 3,4) {
                $value = [double]::Parse($fields[$j], [Globalization.NumberStyles]::Float, [cultureinfo]::InvariantCulture)
                if (![double]::IsFinite($value) -or $value -le 0) { throw "Invalid $name at sample $i." }
                $sample[$name] = $value
            } else {
                if ($fields[$j] -notmatch '^[0-9]+$') { throw "Invalid $name at sample $i." }
                $sample[$name] = [int]$fields[$j]
            }
        }
        if ($sample.Frame -ne ($run.Times.Count + 1)) { throw "Missing or unordered frames in $key." }
        if ($sample.InvalidPoses -or $sample.Steel -gt 24 -or $sample.Timber -gt 7 -or
            $sample.Awake -gt ($sample.Steel + $sample.Timber) -or $sample.Score -gt 3200) {
            throw "Invalid debris or score at sample $i."
        }
        if ($fields[1] -ceq 'Analytic' -and ($sample.Steel -or $sample.Timber -or $sample.MetalHits -or
            $sample.WoodHits -or $sample.FloorHits -or $sample.WallHits -or $sample.WindSamples)) {
            throw "Unexpected physical activity in $key at sample $i."
        }
        $run.Times.Add($sample.DeltaMs)
        $run.DurationMs += $sample.DeltaMs
        $run.PeakMiB = [Math]::Max($run.PeakMiB, $sample.MemoryMiB)
        $run.PeakAwake = [Math]::Max($run.PeakAwake, $sample.Awake)
        $run.Last = [pscustomobject]$sample
    }
    foreach ($mode in 'Analytic','Physics') {
        $runs = foreach ($trial in 1..3) {
            $run = $groups["$mode$trial"]
            if ($run.Times.Count -lt 60 -or $run.DurationMs -lt 5000 -or $run.Last.Score -ne 3200) {
                throw "Incomplete $mode trial $trial."
            }
            $end = $run.Last
            if ($mode -ceq 'Physics' -and ($end.Steel -ne 24 -or $end.Timber -ne 7 -or !$run.PeakAwake -or
                !$end.MetalHits -or !$end.WoodHits -or !$end.FloorHits -or !$end.WindSamples)) {
                throw "Missing bodies, wind or impacts in $mode trial $trial."
            }
            $run
        }
        foreach ($trial in 1..3) { Measure-StormFrames $mode $trial @($runs[$trial - 1]) }
        Measure-StormFrames $mode 'All' $runs
    }
}

$exe = Get-Item -LiteralPath (Join-Path $Package 'TornadoInc.exe')
$binaries = Join-Path $exe.DirectoryName 'TornadoInc/Binaries/Win64'
if (!(Test-Path -LiteralPath "$binaries/TornadoInc-Win64-Shipping.exe" -PathType Leaf) -or
    (Test-Path -LiteralPath "$binaries/TornadoInc.exe") -or $exe.VersionInfo.ProductName -cne 'Tornado Inc QA v5') {
    throw 'A verified Shipping package with the Tornado Inc QA v5 launcher is required.'
}
$gamePath = (Get-Item -LiteralPath "$binaries/TornadoInc-Win64-Shipping.exe").FullName
$functional = Invoke-StormReplay '-CheckPhysics' 120
Test-StormCaptures $functional
Write-Output 'Passed functional physics checks and captured four 1080p frames for inspection.'
if ($FunctionalOnly) {
    Write-Output 'Performance comparison skipped by request.'
    return
}

$benchmark = Invoke-StormReplay '-ComparePhysics' 210
$results = Read-StormTrials (Get-Content -LiteralPath (Join-Path $benchmark 'Physics.csv'))
$timings = Read-StormTimings (Get-Content -LiteralPath (Join-Path $benchmark 'PhysicsTiming.csv')) $results
$metadata = Get-Content -LiteralPath (Join-Path $benchmark 'Physics.txt')
$os = Get-CimInstance -ClassName Win32_OperatingSystem -Property Caption,Version
$summary = [ordered]@{
    OS = "$($os.Caption) $($os.Version)"
    CPU = @(Get-CimInstance -ClassName Win32_Processor -Property Name | ForEach-Object { $_.Name.Trim() })
    Adapters = @(Get-CimInstance -ClassName Win32_VideoController -Property Name,DriverVersion | Select-Object Name,DriverVersion)
    Output = $BenchmarkResolution
    Conditions = $metadata[0]
    RenderDevice = @($metadata -cmatch '^(RHI|GPU|Driver)=')
    Method = 'P95 uses nearest rank. Hitches exceed 33.33 ms. Mode summaries pool all frames, take the maximum final Steel, Timber and Awake counts, and sum final contacts and wind samples across trials. PeakAwake covers every frame.'
    Results = $results
    TimingMethod = 'Latest game and render readings sampled once per tick can lag or repeat. GPU samples arrive independently and can cross measurement boundaries. Sequence counts observations within each stream and trial. DisjointEvents counts history overruns, not lost frames. Empty readings are excluded. Never sum streams or infer a shared source frame.'
    Timings = $timings
}
$report = $summary | ConvertTo-Json -Depth 5
$report | Set-Content -LiteralPath (Join-Path $benchmark 'PhysicsSummary.json') -Encoding utf8NoBOM
Write-Output $report
