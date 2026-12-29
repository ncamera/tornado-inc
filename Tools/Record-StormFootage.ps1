#requires -Version 7.0
# Film the physical game in a disposable profile. Capture time is not a performance measurement.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Package,
    [string]$FFmpeg,
    [string]$Profiles = (Join-Path ([IO.Path]::GetTempPath()) 'TornadoIncQA'),
    [ValidateSet('Crossing', 'Direct', 'Detour', 'Circuit')][string]$Route = 'Crossing',
    [switch]$Preview
)
$ErrorActionPreference = 'Stop'

# Canonical names must match the launcher's case-sensitive QA allowlist.
$Route = switch ($Route) {
    'Circuit' { 'Circuit' }
    'Direct' { 'Direct' }
    'Detour' { 'Detour' }
    'Crossing' { 'Crossing' }
}
$journey = $Route -ne 'Crossing'
if ($Preview -and !$journey) { throw 'Preview requires a journey or circuit route.' }
$mode = if ($journey) { "-Check$Route" } else { '-CheckFootage' }
if ($Preview) { $mode += 'Preview' }
$resolution = if ($journey) { '1280x720' } else { '1920x1080' }
$duration = if ($Route -eq 'Circuit') { 72 } elseif ($journey) { 84 } else { 12 }
$timeout = if ($journey) { 900 } else { 300 }
$ticks = $duration * 60
$frameCount = if ($Preview) { 0 } else { $duration * 30 }

function Invoke-StormCapture([string]$ProfilePath) {
    $launch = @($mode, ('"' + $ProfilePath + '"'), $resolution)
    $deadline = [Diagnostics.Stopwatch]::StartNew()
    $process = Start-Process -FilePath $exe.FullName -WorkingDirectory $exe.DirectoryName -WindowStyle Hidden -ArgumentList $launch -PassThru
    $samples = 0
    $endpointSeen = $false
    while (!$process.WaitForExit(200)) {
        if ($deadline.Elapsed.TotalSeconds -ge $timeout) { throw "Capture timeout. Inspect QA process $($process.Id) and its log." }
        # Exclude other copies, including a player's current session in this package.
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
}

function Test-StormSequence([string]$Saved) {
    $log = @(Get-Content -LiteralPath (Join-Path $Saved 'Footage.txt') | Where-Object { $_.Trim().Length })
    if ($log[-1] -cne "FootageCheck complete failures=0 frames=$frameCount ticks=$ticks" -or
        $log -match 'FootageCheck FAIL' -or @($log -match 'FootageCheck complete').Count -ne 1) {
        throw 'Simulation checks failed. Inspect Footage.txt.'
    }
    if ($journey -and ($log -cnotcontains "Route $Route preview=$([int]$Preview.IsPresent)" -or
        @($log -match '^Route ').Count -ne 1)) {
        throw "Expected a single $Route route marker with matching preview mode."
    }
    $images = Join-Path $Saved 'Screenshots/Windows'
    if ($Preview -and !(Test-Path -LiteralPath $images)) { return }
    $frames = @(Get-ChildItem -LiteralPath $images -File -Filter '*.png' | Sort-Object Name)
    if ($frames.Count -ne $frameCount) { throw "Expected $frameCount frames, found $($frames.Count)." }
    # Width and height in the first eight bytes of the PNG IHDR payload.
    $dimensions = if ($journey) { '00-00-05-00-00-00-02-D0' } else { '00-00-07-80-00-00-04-38' }
    for ($i = 0; $i -lt $frameCount; $i++) {
        $name = 'Frame{0:D4}.png' -f $i
        $file = $frames[$i]
        if ($file.Name -cne $name -or $file.Length -lt 1024) { throw "Missing or empty $name" }
        $reader = [IO.BinaryReader]::new($file.OpenRead())
        try { $bytes = $reader.ReadBytes(24) } finally { $reader.Dispose() }
        if ([BitConverter]::ToString($bytes) -cne "89-50-4E-47-0D-0A-1A-0A-00-00-00-0D-49-48-44-52-$dimensions") {
            throw "Invalid $resolution screenshot $name"
        }
    }
}

function Invoke-StormFFmpeg([string]$Operation, [string[]]$Options) {
    # Use relative paths in this fresh directory so spaces or '%' in a profile do not affect image2.
    $arguments = @('-nostdin', '-hide_banner', '-loglevel', 'error', '-xerror', '-n') + $Options
    $errors = Join-Path $saved "$Operation.log"
    $job = Start-Process -FilePath $encoder.FullName -WorkingDirectory $saved -WindowStyle Hidden -PassThru `
        -ArgumentList $arguments -RedirectStandardError $errors
    if (!$job.WaitForExit($timeout * 1000)) { throw "$Operation timed out. Inspect encoder process $($job.Id)." }
    $job.WaitForExit()
    if ($job.ExitCode -ne 0 -or (Get-Item -LiteralPath $errors).Length) { throw "$Operation failed. Inspect $errors." }
}

function Test-StormDecode([string[]]$Lines) {
    if (!($Lines -cmatch '^#tb 0:\s+1/30$')) { throw 'Decoded time base must be 1/30.' }
    if (!($Lines -cmatch "^#dimensions 0:\s+$resolution$")) { throw "Decoded dimensions must be $resolution." }
    $frameBytes = if ($journey) { 1382400 } else { 3110400 }
    $row = "^\s*0,\s*(\d+),\s*(\d+),\s*1,\s*$frameBytes,\s*([0-9a-f]{32})\s*$"
    $count = 0
    $distinct = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $previous = ''
    $runLength = 0
    foreach ($line in $Lines) {
        if ($line.StartsWith('#') -or !$line.Trim()) { continue }
        # stream, DTS, PTS, duration, yuv420p bytes and checksum. Require each presentation timestamp once.
        if ($line -notmatch $row -or
            [int]$Matches[1] -ne $count -or [int]$Matches[2] -ne $count) {
            throw "Invalid decoded frame $count."
        }
        # This unpaused replay has continuously moving wind. Flag a 100 ms hold or a repeating loop.
        $checksum = $Matches[3]
        $runLength = if ($checksum -eq $previous) { $runLength + 1 } else { 1 }
        if ($runLength -ge 3) { throw "Frozen video through decoded frame $count." }
        $previous = $checksum
        [void]$distinct.Add($checksum)
        $count++
    }
    if ($count -ne $frameCount) { throw "Expected $frameCount decoded frames, found $count." }
    if ($distinct.Count -lt .95 * $count) { throw "Only $($distinct.Count) distinct decoded frames in moving replay." }
}

$exe = Get-Item -LiteralPath (Join-Path $Package 'TornadoInc.exe')
$binaries = Join-Path $exe.DirectoryName 'TornadoInc/Binaries/Win64'
if (!(Test-Path -LiteralPath "$binaries/TornadoInc-Win64-Shipping.exe" -PathType Leaf) -or
    (Test-Path -LiteralPath "$binaries/TornadoInc.exe") -or $exe.VersionInfo.ProductName -cne 'Tornado Inc QA v7') {
    throw 'A verified Shipping package with the Tornado Inc QA v7 launcher is required.'
}
$gamePath = (Get-Item -LiteralPath "$binaries/TornadoInc-Win64-Shipping.exe").FullName
if (!$Preview) {
    if (!$FFmpeg) { throw 'Supply the path to a local FFmpeg executable for recording.' }
    $encoder = Get-Item -LiteralPath $FFmpeg
    if ($encoder.PSIsContainer -or $encoder.Extension -ne '.exe') { throw 'Supply the path to a local FFmpeg executable.' }
}
$profilePath = Join-Path ([IO.Path]::GetFullPath($Profiles)) ([guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $profilePath | Out-Null
Write-Host "QA profile $profilePath"
Invoke-StormCapture $profilePath
$saved = Join-Path $profilePath 'Saved'
Test-StormSequence $saved
if ($Preview) {
    Write-Output "Verified $Route preview, $ticks ticks, $resolution, $duration seconds."
    return
}

Invoke-StormFFmpeg 'Encode' @('-framerate', '30', '-start_number', '0', '-i', 'Screenshots/Windows/Frame%04d.png',
    '-map', '0:v:0', '-an', '-c:v', 'libx264', '-crf', '16', '-pix_fmt', 'yuv420p', '-movflags', '+faststart', "$Route.pending.mp4")
# Preserve timestamps on decode. Automatic frame duplication could conceal missing frames.
Invoke-StormFFmpeg 'Decode' @('-i', "$Route.pending.mp4", '-map', '0:v:0', '-fps_mode', 'passthrough',
    '-f', 'framemd5', 'Decoded.framemd5')
Test-StormDecode (Get-Content -LiteralPath (Join-Path $saved 'Decoded.framemd5'))
$clip = Join-Path $saved "$Route.mp4"
[IO.File]::Move((Join-Path $saved "$Route.pending.mp4"), $clip)
Write-Output "Verified $frameCount frames, $resolution at 30 fps, $duration seconds."
Write-Output $clip
