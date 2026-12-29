#requires -Version 7.0
# Film the physical game in a disposable profile. Capture time is not a performance measurement.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Package,
    [Parameter(Mandatory)][string]$FFmpeg,
    [string]$Profiles = (Join-Path ([IO.Path]::GetTempPath()) 'TornadoIncQA')
)
$ErrorActionPreference = 'Stop'

function Invoke-StormCapture([string]$ProfilePath) {
    $launch = @('-CheckFootage', ('"' + $ProfilePath + '"'), '1920x1080')
    $deadline = [Diagnostics.Stopwatch]::StartNew()
    $process = Start-Process -FilePath $exe.FullName -WorkingDirectory $exe.DirectoryName -WindowStyle Hidden -ArgumentList $launch -PassThru
    $samples = 0
    $endpointSeen = $false
    while (!$process.WaitForExit(200)) {
        if ($deadline.Elapsed.TotalSeconds -ge 300) { throw "Capture timeout. Inspect QA process $($process.Id) and its log." }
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
    if ($log[-1] -cne 'FootageCheck complete failures=0 frames=360 ticks=720' -or
        $log -match 'FootageCheck FAIL' -or @($log -match 'FootageCheck complete').Count -ne 1) {
        throw 'Simulation checks failed. Inspect Footage.txt.'
    }
    $images = Join-Path $Saved 'Screenshots/Windows'
    $frames = @(Get-ChildItem -LiteralPath $images -File -Filter '*.png' | Sort-Object Name)
    if ($frames.Count -ne 360) { throw "Expected 360 frames, found $($frames.Count)." }
    for ($i = 0; $i -lt 360; $i++) {
        $name = 'Frame{0:D4}.png' -f $i
        $file = $frames[$i]
        if ($file.Name -cne $name -or $file.Length -lt 1024) { throw "Missing or empty $name" }
        $reader = [IO.BinaryReader]::new($file.OpenRead())
        try { $bytes = $reader.ReadBytes(24) } finally { $reader.Dispose() }
        # PNG signature and IHDR for 1920 x 1080.
        if ([BitConverter]::ToString($bytes) -cne '89-50-4E-47-0D-0A-1A-0A-00-00-00-0D-49-48-44-52-00-00-07-80-00-00-04-38') {
            throw "Invalid 1080p screenshot $name"
        }
    }
}

function Invoke-StormFFmpeg([string]$Operation, [string[]]$Options) {
    # Use relative paths in this fresh directory so spaces or '%' in a profile do not affect image2.
    $arguments = @('-nostdin', '-hide_banner', '-loglevel', 'error', '-xerror', '-n') + $Options
    $errors = Join-Path $saved "$Operation.log"
    $job = Start-Process -FilePath $encoder.FullName -WorkingDirectory $saved -WindowStyle Hidden -PassThru `
        -ArgumentList $arguments -RedirectStandardError $errors
    if (!$job.WaitForExit(300000)) { throw "$Operation timed out. Inspect encoder process $($job.Id)." }
    $job.WaitForExit()
    if ($job.ExitCode -ne 0 -or (Get-Item -LiteralPath $errors).Length) { throw "$Operation failed. Inspect $errors." }
}

function Test-StormDecode([string[]]$Lines) {
    if (!($Lines -cmatch '^#tb 0:\s+1/30$')) { throw 'Decoded time base must be 1/30.' }
    if (!($Lines -cmatch '^#dimensions 0:\s+1920x1080$')) { throw 'Decoded dimensions must be 1920x1080.' }
    $count = 0
    $distinct = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $previous = ''
    $runLength = 0
    foreach ($line in $Lines) {
        if ($line.StartsWith('#') -or !$line.Trim()) { continue }
        # stream, DTS, PTS, duration, yuv420p bytes and checksum. Require each presentation timestamp once.
        if ($line -notmatch '^\s*0,\s*(\d+),\s*(\d+),\s*1,\s*3110400,\s*([0-9a-f]{32})\s*$' -or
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
    if ($count -ne 360) { throw "Expected 360 decoded frames, found $count." }
    if ($distinct.Count -lt .95 * $count) { throw "Only $($distinct.Count) distinct decoded frames in moving replay." }
}

$exe = Get-Item -LiteralPath (Join-Path $Package 'TornadoInc.exe')
$binaries = Join-Path $exe.DirectoryName 'TornadoInc/Binaries/Win64'
if (!(Test-Path -LiteralPath "$binaries/TornadoInc-Win64-Shipping.exe" -PathType Leaf) -or
    (Test-Path -LiteralPath "$binaries/TornadoInc.exe") -or $exe.VersionInfo.ProductName -cne 'Tornado Inc QA v4') {
    throw 'A verified Shipping package with the Tornado Inc QA v4 launcher is required.'
}
$gamePath = (Get-Item -LiteralPath "$binaries/TornadoInc-Win64-Shipping.exe").FullName
$encoder = Get-Item -LiteralPath $FFmpeg
if ($encoder.PSIsContainer -or $encoder.Extension -ne '.exe') { throw 'Supply the path to a local FFmpeg executable.' }
$profilePath = Join-Path ([IO.Path]::GetFullPath($Profiles)) ([guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $profilePath | Out-Null
Write-Host "QA profile $profilePath"
Invoke-StormCapture $profilePath
$saved = Join-Path $profilePath 'Saved'
Test-StormSequence $saved

Invoke-StormFFmpeg 'Encode' @('-framerate', '30', '-start_number', '0', '-i', 'Screenshots/Windows/Frame%04d.png',
    '-map', '0:v:0', '-an', '-c:v', 'libx264', '-crf', '16', '-pix_fmt', 'yuv420p', '-movflags', '+faststart', 'Crossing.pending.mp4')
# Preserve timestamps on decode. Automatic frame duplication could conceal missing frames.
Invoke-StormFFmpeg 'Decode' @('-i', 'Crossing.pending.mp4', '-map', '0:v:0', '-fps_mode', 'passthrough',
    '-f', 'framemd5', 'Decoded.framemd5')
Test-StormDecode (Get-Content -LiteralPath (Join-Path $saved 'Decoded.framemd5'))
$clip = Join-Path $saved 'Crossing.mp4'
[IO.File]::Move((Join-Path $saved 'Crossing.pending.mp4'), $clip)
Write-Output "Verified 360 frames, 1920x1080 at 30 fps, 12 seconds."
Write-Output $clip
