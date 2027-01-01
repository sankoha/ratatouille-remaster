# RemyMaster one-command core release builder
# ---------------------------------------------------------------------------
# Builds the suite, assembles the player "Core" package in a staging folder
# outside the repository, creates the RAR archive, tests it with WinRAR and
# writes a SHA-256 manifest. Nothing is uploaded automatically.
#
# Example:
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\make_release.ps1 -Version 1.4
#   ... -Version 1.4 -RunMatrix -KeepStage        # also run the 4-profile matrix
#   ... -Version 1.4 -SkipRar                     # stage + manifest only (dry run)
#   ... -Version 1.4 -WithCutscenes -CutscenesSource G:\Games\Ratatouille\_cutscenes
#                                                 # Core + the optional HD cutscene frames
#
# The staging list is the 1.2 release list plus the docs mirror: the three
# built binaries, the shipped remymaster.ini, launcher art, remymaster-bink.ini,
# the player docs/helpers, a docs\ folder (manual, tested builds, gallery
# images, cutscene supply, localisation, ideas) so the docs/... links work
# inside the extracted package too, _bink_proxy\binkw32.dll (built from
# src\binkw32), _extras\audio_hq (from the live game folder), _hd and _hd_2d
# (from the repo).
# With -WithCutscenes the optional generated HD cutscene frames (_cutscenes\,
# jpg frames only; the game movies themselves are never packaged) are added
# from -CutscenesSource (default: <RepoRoot>\_cutscenes). That archive is the
# complete "Core + HD cutscenes" package and is much bigger.
# No game executables, no .bik movies, no logs, no diagnostics are packaged.
param(
    [Parameter(Mandatory = $true)][string]$Version,
    [string]$GameSource = 'G:\Games\Ratatouille',
    [string]$RepoRoot = '',
    [string]$OutRoot = 'E:\RemyMaster-release',
    [switch]$SkipBuild,
    [switch]$SkipRar,
    [switch]$KeepStage,
    [switch]$AllowDirty,
    [switch]$RunMatrix,
    [switch]$WithCutscenes,
    [string]$CutscenesSource = ''
)
$ErrorActionPreference = 'Stop'
# Windows PowerShell 5 leaves $PSScriptRoot empty in the param() block, so
# resolve the default repository root here instead.
if (-not $RepoRoot) { $RepoRoot = Split-Path -Parent $PSScriptRoot }
function Step([string]$m) { Write-Output ("[{0}] {1}" -f (Get-Date -Format HH:mm:ss), $m) }
function Fail([string]$m) { throw $m }

if ($Version -notmatch '^\d+\.\d+([.]\d+)?$') { Fail "Version must look like 1.3 or 1.3.1 (got '$Version')" }
$live = Get-Process -Name overlay -ErrorAction SilentlyContinue
if ($live) { Fail "overlay.exe is running (pid $($live[0].Id)) - close the game first." }

$RepoRoot = (Resolve-Path -LiteralPath $RepoRoot).Path
$verDir = "RemyMaster-$Version"
$stageRoot = Join-Path $OutRoot "stage-$Version"
$stage = Join-Path $stageRoot $verDir
$archive = Join-Path $OutRoot "$verDir-Core.rar"
$rar = 'C:\Program Files\WinRAR\Rar.exe'
New-Item -ItemType Directory -Force -Path $OutRoot | Out-Null

# ---------------------------------------------------------------------------
# 0. Repository state
# ---------------------------------------------------------------------------
Push-Location $RepoRoot
try {
    $dirty = @(git status --porcelain)
    $head = (git rev-parse --short HEAD 2>$null)
    if ($dirty.Count -gt 0) {
        if (-not $AllowDirty) { Fail "Working tree is not clean ($($dirty.Count) entries). Commit first or pass -AllowDirty for a local test build." }
        Step "WARNING: packaging a dirty working tree ($($dirty.Count) uncommitted entries)"
    }
    Step "repo $RepoRoot at $head"

    # -----------------------------------------------------------------------
    # 1. Build
    # -----------------------------------------------------------------------
    if (-not $SkipBuild) {
        Step "building (cmd /c build.bat)"
        cmd /c build.bat | Out-Host
        if ($LASTEXITCODE -ne 0) { Fail "build.bat failed ($LASTEXITCODE)" }
    } else {
        Step "skipping build (-SkipBuild)"
    }
} finally { Pop-Location }

foreach ($f in 'RemyMaster.exe', 'remymaster.dll', 'RemyMaster-Doctor.exe') {
    if (-not (Test-Path (Join-Path $RepoRoot "build\$f"))) { Fail "missing build\$f" }
}

# -----------------------------------------------------------------------
# 2. Optional stability matrix (current suite overlay.exe, 4 profiles)
# -----------------------------------------------------------------------
if ($RunMatrix) {
    Step "running stability matrix (4 profiles on the isolated copy)"
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $RepoRoot 'tools\stability_matrix.ps1')
    if ($LASTEXITCODE -ne 0) { Fail "stability matrix failed ($LASTEXITCODE)" }
}

# -----------------------------------------------------------------------
# 3. Stage
# -----------------------------------------------------------------------
Step "staging $stage"
if (Test-Path $stageRoot) { Remove-Item -LiteralPath $stageRoot -Recurse -Force }
New-Item -ItemType Directory -Force -Path $stage | Out-Null

function Copy-Checked([string]$from, [string]$to) {
    if (-not (Test-Path -LiteralPath $from)) { Fail "staging source missing: $from" }
    Copy-Item -LiteralPath $from -Destination $to -Force
}

# binaries
foreach ($f in 'RemyMaster.exe', 'remymaster.dll', 'RemyMaster-Doctor.exe') {
    Copy-Checked (Join-Path $RepoRoot "build\$f") (Join-Path $stage $f)
}
# shipped default config + launcher art + bink settings
Copy-Checked (Join-Path $RepoRoot 'packaging\remymaster.ini') (Join-Path $stage 'remymaster.ini')
Copy-Checked (Join-Path $RepoRoot 'assets\remymaster-art-hd.png') (Join-Path $stage 'remymaster-art.png')
@('[bink]', 'scale=4', 'use_frames=1', 'prefetch=1', 'prefetch_ahead=6', 'prefetch_threads=3') |
    Set-Content -LiteralPath (Join-Path $stage 'remymaster-bink.ini') -Encoding ASCII

# player docs and helpers
foreach ($pair in @(
        @('packaging\README.md', 'README.md'),
        @('packaging\INSTALL.md', 'INSTALL.md'),
        @('packaging\INSTALL.txt', 'INSTALL.txt'),
        @('packaging\MANUAL.md', 'MANUAL.md'),
        @('docs\TESTED-BUILDS.md', 'TESTED-BUILDS.md'),
        @('CHANGELOG.md', 'CHANGELOG.md'),
        @('ROADMAP.md', 'ROADMAP.md'),
        @('packaging\install.bat', 'install.bat'),
        @('packaging\cutscenes.bat', 'cutscenes.bat'),
        @('packaging\uninstall.bat', 'uninstall.bat'))) {
    Copy-Checked (Join-Path $RepoRoot $pair[0]) (Join-Path $stage $pair[1])
}

# docs\ mirror so the links in README.md / INSTALL.md (docs/...) work inside
# the extracted package as well as on GitHub. The root copies above stay for
# people who just open the folder.
$stageDocs = Join-Path $stage 'docs'
New-Item -ItemType Directory -Force -Path $stageDocs | Out-Null
foreach ($f in 'TESTED-BUILDS.md', 'MANUAL.md', 'GALLERY.md', 'CUTSCENE-SUPPLY.md', 'LOCALISATION.md', 'IDEAS.md', 'launcher.png', 'ratatouille-logo.png') {
    Copy-Checked (Join-Path $RepoRoot "docs\$f") (Join-Path $stageDocs $f)
}
New-Item -ItemType Directory -Force -Path (Join-Path $stageDocs 'gallery') | Out-Null
Get-ChildItem -LiteralPath (Join-Path $RepoRoot 'docs\gallery') -File | ForEach-Object {
    Copy-Checked $_.FullName (Join-Path $stageDocs 'gallery')
}

# Bink proxy (from src\binkw32\build_binkproxy_v10.bat): the copy in the live
# Rat folder is the proxy when the original Bink DLL was backed up as
# binkw32_orig.dll. Refuse anything that does not carry the proxy markers.
$proxy = Join-Path $GameSource 'Rat\binkw32.dll'
if (-not (Test-Path -LiteralPath $proxy)) { Fail "Bink proxy not found at $proxy" }
$marker = [System.Text.Encoding]::ASCII.GetString([System.IO.File]::ReadAllBytes($proxy))
if (($marker -notmatch 'remymaster-bink\.ini') -or ($marker -notmatch 'remy bink proxy')) {
    Fail "Rat\binkw32.dll at $GameSource is not the RemyMaster Bink proxy (markers missing). Install the proxy first or build src\binkw32\build_binkproxy_v10.bat."
}
New-Item -ItemType Directory -Force -Path (Join-Path $stage '_bink_proxy') | Out-Null
Copy-Checked $proxy (Join-Path $stage '_bink_proxy\binkw32.dll')

# HQ audio remaster (generated set from the live folder; never game originals)
$audioSrc = Join-Path $GameSource '_extras\audio_hq'
if (-not (Test-Path -LiteralPath (Join-Path $audioSrc 'audio_hq.dat'))) {
    Fail "HQ audio set not found: $audioSrc\audio_hq.dat (expected 288 WAV + audio_hq.dat)"
}
New-Item -ItemType Directory -Force -Path (Join-Path $stage '_extras\audio_hq') | Out-Null
Copy-Item -Path (Join-Path $audioSrc '*') -Destination (Join-Path $stage '_extras\audio_hq') -Recurse -Force

# HD texture packs from the repository
foreach ($d in '_hd', '_hd_2d') {
    $src = Join-Path $RepoRoot $d
    if (-not (Test-Path -LiteralPath $src)) { Fail "missing pack folder $src" }
    Copy-Item -LiteralPath $src -Destination (Join-Path $stage $d) -Recurse -Force
}

# Optional HD cutscene frames (generated art; never the original .bik movies).
# Logs are skipped: they are not part of the player pack and the safety scan
# below rejects them anyway.
if ($WithCutscenes) {
    $csSrc = if ($CutscenesSource) { $CutscenesSource } else { Join-Path $RepoRoot '_cutscenes' }
    if (-not (Test-Path -LiteralPath $csSrc)) {
        Fail "HD cutscene frames not found: $csSrc (pass -CutscenesSource or omit -WithCutscenes)"
    }
    $csSrc = (Resolve-Path -LiteralPath $csSrc).Path
    Step "staging HD cutscene frames from $csSrc (no logs, no game movies)"
    $csDst = Join-Path $stage '_cutscenes'
    New-Item -ItemType Directory -Force -Path $csDst | Out-Null
    $csCount = 0
    Get-ChildItem -LiteralPath $csSrc -Recurse -File | Where-Object {
        $_.Name -notmatch '(?i)\.(log|tmp|bak|bmp)$'
    } | ForEach-Object {
        $rel = $_.FullName.Substring($csSrc.Length + 1)
        $dst = Join-Path $csDst $rel
        $parent = Split-Path -Parent $dst
        if (-not (Test-Path -LiteralPath $parent)) { New-Item -ItemType Directory -Force -Path $parent | Out-Null }
        Copy-Item -LiteralPath $_.FullName -Destination $dst -Force
        $csCount++
    }
    Step "staged $csCount HD cutscene files in _cutscenes\"
}

# safety scan: the player package must never contain game files or logs
$bad = @(Get-ChildItem -LiteralPath $stage -Recurse -File | Where-Object {
        $_.Name -match '(?i)^overlay(_win2k)?\.exe$' -or $_.Name -match '(?i)\.bik$' -or
        $_.Name -match '(?i)\.log$' -or $_.Name -match '(?i)^RemyMaster-diagnostics\.txt$' -or
        $_.Name -match '(?i)\.(bmp|tmp|bak)$'
    })
if ($bad.Count -gt 0) { Fail ("forbidden files in stage: " + (($bad | ForEach-Object { $_.FullName }) -join ', ')) }

$files = @(Get-ChildItem -LiteralPath $stage -Recurse -File)
$dirs = @(Get-ChildItem -LiteralPath $stage -Recurse -Directory)
$totalBytes = ($files | Measure-Object Length -Sum).Sum
Step ("staged {0} files in {1} folders, {2:N1} MB" -f $files.Count, ($dirs.Count + 1), ($totalBytes / 1MB))

# manifest of the staged tree (hashes only, no game data)
$manifest = Join-Path $OutRoot "MANIFEST-$Version.txt"
$lines = New-Object System.Collections.Generic.List[string]
$kind = if ($WithCutscenes) { 'core + HD cutscenes package' } else { 'core package' }
$lines.Add("RemyMaster $Version $kind manifest - $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')")
$lines.Add("repo commit: $head" + $(if ($dirty.Count -gt 0) { ' (dirty working tree)' } else { '' }))
$lines.Add("files: $($files.Count)   folders: $($dirs.Count + 1)   bytes: $totalBytes")
$lines.Add('')
foreach ($f in ($files | Sort-Object FullName)) {
    $rel = $f.FullName.Substring($stage.Length + 1)
    $h = (Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256).Hash.ToLower()
    $lines.Add(("{0}  {1,10}  {2}" -f $h, $f.Length, $rel))
}
$lines | Set-Content -LiteralPath $manifest -Encoding ASCII
Step "manifest written: $manifest"

$binInfo = foreach ($f in 'RemyMaster.exe', 'remymaster.dll', 'RemyMaster-Doctor.exe', '_bink_proxy\binkw32.dll', 'remymaster.ini', 'remymaster-art.png') {
    $p = Join-Path $stage $f
    $h = (Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash.ToLower()
    "  {0,-28} {1,9} bytes  sha256 {2}" -f $f, (Get-Item -LiteralPath $p).Length, $h
}

# -----------------------------------------------------------------------
# 4. Archive + test + checksum
# -----------------------------------------------------------------------
if ($SkipRar) {
    Step "skipping archive (-SkipRar); stage kept for inspection"
    $KeepStage = $true
} else {
    if (-not (Test-Path -LiteralPath $rar)) { Fail "WinRAR not found at $rar" }
    if (Test-Path -LiteralPath $archive) { Remove-Item -LiteralPath $archive -Force }
    Step "creating $(Split-Path -Leaf $archive) (RAR5, -m5 -md32m)"
    Push-Location $stageRoot
    try {
        & $rar a -r -m5 -md32m -idq $archive $verDir
        if ($LASTEXITCODE -ne 0) { Fail "Rar.exe a failed ($LASTEXITCODE)" }
        & $rar t -idq $archive
        if ($LASTEXITCODE -ne 0) { Fail "Rar.exe t (archive test) failed ($LASTEXITCODE)" }
    } finally { Pop-Location }
    $sha = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLower()
    $size = (Get-Item -LiteralPath $archive).Length
    $sums = Join-Path $OutRoot "SHA256SUMS-$Version.txt"
    "$sha  $(Split-Path -Leaf $archive)" | Set-Content -LiteralPath $sums -Encoding ASCII
    Step ("archive OK: {0}  {1:N0} bytes  sha256 {2}" -f (Split-Path -Leaf $archive), $size, $sha)
    Step "checksum file: $sums"
}

if (-not $KeepStage) {
    Step "removing staging folder $stageRoot"
    Remove-Item -LiteralPath $stageRoot -Recurse -Force -ErrorAction SilentlyContinue
} else {
    Step "stage kept at $stage"
}

Write-Output ""
Write-Output "RemyMaster $Version package summary ($kind)"
Write-Output "  commit: $head"
$binInfo | ForEach-Object { Write-Output $_ }
if (-not $SkipRar) { Write-Output ("  archive: {0}  ({1:N0} bytes)" -f $archive, (Get-Item -LiteralPath $archive).Length) }
Write-Output "  next: review CHANGELOG/README, publish on GitHub (tag v$Version), upload the RAR and paste the SHA-256; test the download URL."
