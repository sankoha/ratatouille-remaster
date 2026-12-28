# Builds a labelled contact sheet (cols x rows of 16:9 thumbnails) from frames.
# Usage: powershell -File make_sheet.ps1 -List "a.png|b.png" -Out sheet.png [-Cols 3] [-CellW 600]
param([string]$List, [string]$Out, [int]$Cols = 3, [int]$CellW = 600)
$Files = @($List -split '\|' | Where-Object { $_ })
Add-Type -AssemblyName System.Drawing
$cw = $CellW; $ch = [int]($CellW * 9 / 16); $pad = 6; $lab = 18
$rows = [int][Math]::Ceiling($Files.Count / $Cols)
if ($rows -lt 1) { $rows = 1 }
$sheet = New-Object System.Drawing.Bitmap ([int]($Cols * ($cw + $pad) + $pad)), ([int]($rows * ($ch + $lab + $pad) + $pad))
$g = [System.Drawing.Graphics]::FromImage($sheet)
$g.Clear([System.Drawing.Color]::FromArgb(24, 24, 28))
$g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$font = New-Object System.Drawing.Font("Segoe UI", 9)
$brush = [System.Drawing.Brushes]::White
$k = 0
foreach ($f in $Files) {
  if (-not (Test-Path -LiteralPath $f)) { $k++; continue }
  $b = [System.Drawing.Bitmap]::FromFile($f)
  $x = [int](($k % $Cols) * ($cw + $pad) + $pad)
  $y = [int]([Math]::Floor($k / $Cols) * ($ch + $lab + $pad) + $pad)
  $dst = New-Object System.Drawing.Rectangle -ArgumentList @($x, $y, $cw, $ch)
  $g.DrawImage($b, $dst)
  $name = [System.IO.Path]::GetFileNameWithoutExtension($f)
  $g.DrawString(("{0}  ({1}x{2})" -f $name, $b.Width, $b.Height), $font, $brush, [single]$x, [single]($y + $ch + 1))
  $b.Dispose()
  $k++
}
$g.Dispose()
$sheet.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$sheet.Dispose()
"sheet -> $Out ($($Files.Count) cells, $Cols cols)"
