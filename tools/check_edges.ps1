# Checks captured game frames (prefix_N.png) for the 1-px top-row / left-column
# artifact: row 0 should match row 1 and column 0 should match column 1.
# Usage: powershell -File check_edges.ps1 -Prefix C:\...\frame -Count 15
param([string]$Prefix, [int]$Count = 15)
Add-Type -AssemblyName System.Drawing

function MeanDiffRow($bmp, $y1, $y2) {
  $sum = 0; $n = 0
  $stepX = [Math]::Max(1, [int]($bmp.Width / 300))
  for ($x = 2; $x -lt $bmp.Width - 2; $x += $stepX) {
    $a = $bmp.GetPixel($x, $y1); $b = $bmp.GetPixel($x, $y2)
    $sum += [Math]::Abs($a.R - $b.R) + [Math]::Abs($a.G - $b.G) + [Math]::Abs($a.B - $b.B); $n += 3
  }
  return $sum / [double]$n
}
function MeanDiffCol($bmp, $x1, $x2) {
  $sum = 0; $n = 0
  $stepY = [Math]::Max(1, [int]($bmp.Height / 300))
  for ($y = 2; $y -lt $bmp.Height - 2; $y += $stepY) {
    $a = $bmp.GetPixel($x1, $y); $b = $bmp.GetPixel($x2, $y)
    $sum += [Math]::Abs($a.R - $b.R) + [Math]::Abs($a.G - $b.G) + [Math]::Abs($a.B - $b.B); $n += 3
  }
  return $sum / [double]$n
}

$bad = 0; $seen = 0
for ($i = 0; $i -lt $Count; $i++) {
  $f = "$Prefix`_$i.png"
  if (-not (Test-Path -LiteralPath $f)) { continue }
  $b = [System.Drawing.Bitmap]::FromFile($f)
  $seen++
  # skip all-black frames (nothing rendered yet)
  $lit = 0
  for ($x = 30; $x -lt $b.Width; $x += [Math]::Max(1, [int]($b.Width / 40))) {
    $c = $b.GetPixel($x, [int]($b.Height / 2)); if (($c.R + $c.G + $c.B) -gt 12) { $lit++ }
  }
  $dr = MeanDiffRow $b 0 1
  $dc = MeanDiffCol $b 0 1
  $flag = ""
  if ($lit -gt 0 -and ($dr -gt 10 -or $dc -gt 10)) { $flag = "  <-- STRIP"; $bad++ }
  "{0,2}: {1}x{2} lit={3,2} row0-vs-row1={4,5:N1} col0-vs-col1={5,5:N1}{6}" -f $i, $b.Width, $b.Height, $lit, $dr, $dc, $flag
  $b.Dispose()
}
"frames checked: $seen, frames with strip: $bad"
