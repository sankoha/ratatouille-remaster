# RemyMaster stability matrix
# Runs the suite in an isolated copy of the game (never the live install) at
# several resolutions, triggers one back-buffer dump per run, and checks the
# log for: build verdict, "done: N ok, 0 failed", READY, D3D9 device size and
# back-buffer dump size. Each profile is retried once if the first launch
# stalls before device creation.
#
# Example:
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\stability_matrix.ps1
#   ... -Profiles 1080p-16x9:1920:1080:100,2160p-4k:3840:2160:100 -KeepWork
param(
    [string]$GameSource = 'G:\Games\Ratatouille',
    [string]$RepoRoot = 'C:\Users\ICY\Documents\Default Project\ratatouille-remaster',
    [string]$WorkRoot = 'E:\RemyMaster-release\stability',
    [string[]]$Profiles = @(
        '1080p-16x9:1920:1080:100',
        '1440p-16x9:2560:1440:100',
        '1440p-21x9:3440:1440:112',
        '2160p-4k:3840:2160:100'
    ),
    [int]$FpsLimit = 120,
    [int]$Attempts = 2,
    [switch]$KeepWork,
    [switch]$SkipCopy
)
$ErrorActionPreference = 'Stop'
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class RMStab {
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
}
"@
[RMStab]::SetProcessDPIAware() | Out-Null
function Log([string]$m) { Write-Output ("[{0}] {1}" -f (Get-Date -Format HH:mm:ss), $m) }

$live = Get-Process -Name overlay -ErrorAction SilentlyContinue
if ($live) { throw "overlay.exe is already running (pid $($live[0].Id)) - close the game before running the stability matrix." }

$suite = Join-Path $WorkRoot 'base\suite'
$results = Join-Path $WorkRoot 'results'
New-Item -ItemType Directory -Force -Path $WorkRoot, $results | Out-Null

if (-not ($SkipCopy -and (Test-Path (Join-Path $suite 'RemyMaster.exe')))) {
    Log "creating isolated suite copy at $suite"
    if (Test-Path $suite) { Remove-Item $suite -Recurse -Force }
    New-Item -ItemType Directory -Force -Path $suite | Out-Null
    foreach ($d in 'Rat', 'LIBPC_Common') {
        $src = Join-Path $GameSource $d
        if (-not (Test-Path $src)) { throw "missing game folder: $src" }
        & robocopy $src (Join-Path $suite $d) /E /NFL /NDL /NJH /NJS /NP /R:1 /W:1 | Out-Null
        if ($LASTEXITCODE -ge 8) { throw "robocopy failed for $d (exit $LASTEXITCODE)" }
    }
    $orig = Join-Path $suite 'Rat\binkw32_orig.dll'
    if (Test-Path $orig) { Copy-Item $orig (Join-Path $suite 'Rat\binkw32.dll') -Force }
    foreach ($f in 'RemyMaster.exe', 'remymaster.dll', 'RemyMaster-Doctor.exe') {
        Copy-Item (Join-Path $RepoRoot "build\$f") (Join-Path $suite $f) -Force
    }
    foreach ($f in 'remymaster.ini', 'README.md', 'INSTALL.md', 'INSTALL.txt', 'MANUAL.md') {
        $p = if ($f -eq 'INSTALL.txt') { Join-Path $RepoRoot 'packaging\INSTALL.txt' } else { Join-Path $RepoRoot "packaging\$f" }
        if (Test-Path $p) { Copy-Item $p (Join-Path $suite $f) -Force }
    }
    foreach ($d in '_hd', '_hd_2d') {
        $src = Join-Path $RepoRoot $d
        if (Test-Path $src) {
            & robocopy $src (Join-Path $suite $d) /E /NFL /NDL /NJH /NJS /NP /R:1 /W:1 | Out-Null
            if ($LASTEXITCODE -ge 8) { throw "robocopy failed for $d (exit $LASTEXITCODE)" }
        }
    }
    $audioDat = Join-Path $GameSource '_extras\audio_hq\audio_hq.dat'
    if (Test-Path $audioDat) {
        New-Item -ItemType Directory -Force -Path (Join-Path $suite '_extras\audio_hq') | Out-Null
        Copy-Item $audioDat (Join-Path $suite '_extras\audio_hq\audio_hq.dat') -Force
    }
    $proxy = Join-Path $GameSource '_bink_proxy\binkw32.dll'
    if (Test-Path $proxy) {
        New-Item -ItemType Directory -Force -Path (Join-Path $suite '_bink_proxy') | Out-Null
        Copy-Item $proxy (Join-Path $suite '_bink_proxy\binkw32.dll') -Force
    }
    Log "isolated copy ready"
} else {
    Log "reusing existing isolated suite at $suite"
}

function Write-ProfileIni([string]$ini, [int]$w, [int]$h, [int]$fov) {
    $lines = @(
        '; RemyMaster stability-matrix profile - generated automatically',
        'mode=borderless',
        "width=$w",
        "height=$h",
        "fov=$fov",
        'uncap_fps=1',
        "fps_limit=$FpsLimit",
        'far_view=1', 'fog=1', 'autosave=1', 'popup_menu=0', 'console=0', 'no_bonks=0',
        'bugfix_shadows=1', 'invert_y=0', 'cursor_fix=1', 'cursor_autohide=1', 'run_unfocused=1',
        'hd_textures=1', 'hq_audio=1', 'pad_cam_speed=3.0', 'vsync=0', 'aniso=1',
        'fps_counter=1', 'text_scale=1.0', 'compat_mode=0'
    )
    Set-Content -LiteralPath $ini -Value $lines -Encoding ASCII
}

function Invoke-ProfileOnce([string]$name, [int]$w, [int]$h, [int]$fov, [string]$resDir, [string]$dumpDir, [string]$logPath) {
    $oldEnv = $env:REMYMASTER_BBDUMP
    $env:REMYMASTER_BBDUMP = $dumpDir
    $launcher = $null; $ov = $null; $hwnd = [IntPtr]::Zero
    $r = [ordered]@{ Ok = 0; Failed = -1; Ready = $false; DevW = 0; DevH = 0; DumpW = 0; DumpH = 0; Build = '(no log)'; Compat = ''; Error = '' }
    try {
        $launcher = Start-Process -FilePath (Join-Path $suite 'RemyMaster.exe') -WorkingDirectory $suite -PassThru
        for ($i = 0; $i -lt 60 -and $hwnd -eq [IntPtr]::Zero; $i++) {
            Start-Sleep -Milliseconds 150
            $hwnd = [RMStab]::FindWindow('RemyMasterWnd', 'RemyMaster - Ratatouille Remaster')
        }
        if ($hwnd -eq [IntPtr]::Zero) { throw 'launcher window not found' }
        Start-Sleep -Milliseconds 900
        $lp = [IntPtr]((677 -shl 16) -bor 154)
        [RMStab]::PostMessage($hwnd, 0x0201, [IntPtr]1, $lp) | Out-Null
        [RMStab]::PostMessage($hwnd, 0x0202, [IntPtr]0, $lp) | Out-Null
        $deadline = (Get-Date).AddSeconds(20)
        while ((Get-Date) -lt $deadline -and -not $ov) {
            $ov = Get-Process -Name overlay -ErrorAction SilentlyContinue | Select-Object -First 1
            if (-not $ov) { Start-Sleep -Milliseconds 200 }
        }
        if (-not $ov) { throw 'overlay.exe did not start' }
        $deadline = (Get-Date).AddSeconds(40)
        $raw = $null
        while ((Get-Date) -lt $deadline) {
            if ((Test-Path $logPath) -and ((Get-Content -LiteralPath $logPath -Raw -ErrorAction SilentlyContinue) -match '(?m)^READY\r?$')) { break }
            Start-Sleep -Milliseconds 300
        }
        # wait until the logged device resolution shows up (first rendered frame)
        $deadline = (Get-Date).AddSeconds(25)
        while ((Get-Date) -lt $deadline) {
            $raw = if (Test-Path $logPath) { Get-Content -LiteralPath $logPath -Raw -ErrorAction SilentlyContinue } else { $null }
            if ($raw -and ($raw -match 'd3d9 device: (\d+)x(\d+)')) { break }
            Start-Sleep -Milliseconds 300
        }
        if (-not ($raw -and ($raw -match 'd3d9 device: (\d+)x(\d+)'))) { throw 'no d3d9 device line in remymaster.log' }
        Start-Sleep -Milliseconds 1500
        Set-Content -LiteralPath (Join-Path $dumpDir 'trigger') -Value 'x' -Encoding ASCII
        $shot = Join-Path $dumpDir 'shot_000.bmp'
        $deadline = (Get-Date).AddSeconds(20)
        while ((Get-Date) -lt $deadline -and -not (Test-Path $shot)) { Start-Sleep -Milliseconds 300 }
        Start-Sleep -Milliseconds 300
        if (Test-Path $shot) {
            $fs = [System.IO.File]::OpenRead($shot)
            try {
                $hdr = New-Object byte[] 54
                [void]$fs.Read($hdr, 0, 54)
                $r.DumpW = [BitConverter]::ToInt32($hdr, 18)
                $r.DumpH = [BitConverter]::ToInt32($hdr, 22)
            } finally { $fs.Close() }
            Copy-Item $shot (Join-Path $resDir 'first-frame.bmp') -Force
        }
        Start-Sleep -Milliseconds 300
        $raw = Get-Content -LiteralPath $logPath -Raw
        Copy-Item $logPath (Join-Path $resDir 'remymaster.log') -Force
        if ($raw -match 'done: (\d+) ok, (\d+) failed') { $r.Ok = [int]$Matches[1]; $r.Failed = [int]$Matches[2] }
        $r.Ready = [bool]($raw -match '(?m)^READY\r?$')
        if ($raw -match 'd3d9 device: (\d+)x(\d+)') { $r.DevW = [int]$Matches[1]; $r.DevH = [int]$Matches[2] }
        if ($raw -match '(?m)^(build:.*)$') { $r.Build = $Matches[1] }
        if ($raw -match '(?m)^(info  compat_mode.*)$') { $r.Compat = $Matches[1] }
    } catch {
        $r.Error = $_.Exception.Message
        if (Test-Path $logPath) {
            $raw = Get-Content -LiteralPath $logPath -Raw -ErrorAction SilentlyContinue
            Copy-Item $logPath (Join-Path $resDir 'remymaster.log') -Force
            if ($raw -match 'done: (\d+) ok, (\d+) failed') { $r.Ok = [int]$Matches[1]; $r.Failed = [int]$Matches[2] }
            $r.Ready = [bool]($raw -match '(?m)^READY\r?$')
            if ($raw -match 'd3d9 device: (\d+)x(\d+)') { $r.DevW = [int]$Matches[1]; $r.DevH = [int]$Matches[2] }
            if ($raw -match '(?m)^(build:.*)$') { $r.Build = $Matches[1] }
        }
    } finally {
        if ($ov) { Stop-Process -Id $ov.Id -Force -ErrorAction SilentlyContinue; Start-Sleep -Milliseconds 700 }
        if ($launcher -and -not $launcher.HasExited) { Stop-Process -Id $launcher.Id -Force -ErrorAction SilentlyContinue }
        Start-Sleep -Milliseconds 300
        if ($oldEnv) { $env:REMYMASTER_BBDUMP = $oldEnv } else { Remove-Item Env:\REMYMASTER_BBDUMP -ErrorAction SilentlyContinue }
        if (Test-Path $dumpDir) { Remove-Item $dumpDir -Recurse -Force -ErrorAction SilentlyContinue }
    }
    return $r
}

$resultsList = New-Object System.Collections.ArrayList
foreach ($prof in $Profiles) {
    $parts = $prof -split ':'
    if ($parts.Count -ne 4) { throw "bad profile '$prof' (expected name:width:height:fov)" }
    $name = $parts[0]; [int]$w = $parts[1]; [int]$h = $parts[2]; [int]$fov = $parts[3]
    $resDir = Join-Path $results $name
    $logPath = Join-Path $suite 'remymaster.log'
    Write-ProfileIni (Join-Path $suite 'remymaster.ini') $w $h $fov
    Log "running profile $name (${w}x${h}, fov $fov, fps $FpsLimit)"
    $r = $null
    for ($attempt = 1; $attempt -le $Attempts; $attempt++) {
        $dumpDir = Join-Path $resDir 'dump'
        if (Test-Path $resDir) { Remove-Item $resDir -Recurse -Force }
        New-Item -ItemType Directory -Force -Path $dumpDir | Out-Null
        if (Test-Path $logPath) { Remove-Item $logPath -Force }
        $r = Invoke-ProfileOnce $name $w $h $fov $resDir $dumpDir $logPath
        $pass = ($r.Failed -eq 0) -and ($r.Ok -gt 0) -and $r.Ready -and ($r.DevW -eq $w) -and ($r.DevH -eq $h) -and ($r.DumpW -eq $w) -and ($r.DumpH -eq $h)
        if ($pass) { break }
        if ($attempt -lt $Attempts) { Log ("  attempt {0} failed ({1}) - retrying" -f $attempt, $r.Error) }
    }
    $pass = ($r.Failed -eq 0) -and ($r.Ok -gt 0) -and $r.Ready -and ($r.DevW -eq $w) -and ($r.DevH -eq $h) -and ($r.DumpW -eq $w) -and ($r.DumpH -eq $h)
    $status = if ($pass) { 'PASS' } else { 'FAIL' }
    Log ("  {0}: ok={1} fail={2} READY={3} device={4}x{5} dump={6}x{7}{8}" -f $status, $r.Ok, $r.Failed, $r.Ready, $r.DevW, $r.DevH, $r.DumpW, $r.DumpH, $(if ($r.Error) { " error=$($r.Error)" } else { '' }))
    [void]$resultsList.Add([pscustomobject]@{
        Profile = $name; Status = $status; Ok = $r.Ok; Failed = $r.Failed; Ready = $r.Ready
        Device = "$($r.DevW)x$($r.DevH)"; Dump = "$($r.DumpW)x$($r.DumpH)"; Build = $r.Build; Error = $r.Error
    })
}

$table = $resultsList | Select-Object Profile, Status, Ok, Failed, Ready, Device, Dump, Build | Format-Table -AutoSize | Out-String -Width 300
Write-Output $table
$summaryPath = Join-Path $results 'summary.txt'
@("RemyMaster stability matrix - $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')", "Suite: $suite", '', $table) | Set-Content -LiteralPath $summaryPath -Encoding UTF8
Log "summary written to $summaryPath"

if (-not $KeepWork) {
    Log "removing isolated suite copy (results kept in $results)"
    if (Test-Path (Join-Path $WorkRoot 'base')) { Remove-Item (Join-Path $WorkRoot 'base') -Recurse -Force -ErrorAction SilentlyContinue }
}
if (@($resultsList | Where-Object { $_.Status -ne 'PASS' }).Count -gt 0) { exit 1 }
exit 0
