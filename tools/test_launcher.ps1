Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class W {
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool IsWindow(IntPtr h);
  public struct RECT { public int L, T, R, B; }
}
"@
[W]::SetProcessDPIAware() | Out-Null
$root = "G:\Games\Ratatouille"
$tmp = "C:\Users\ICY\AppData\Local\Temp\opencode"

function Shot($hwnd, $path) {
  $r = New-Object W+RECT; [W]::GetWindowRect($hwnd, [ref]$r) | Out-Null
  $w = $r.R - $r.L; $h = $r.B - $r.T
  $bmp = New-Object System.Drawing.Bitmap $w, $h
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen($r.L, $r.T, 0, 0, (New-Object System.Drawing.Size $w, $h))
  $g.Dispose()
  $bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
  "shot ${w}x${h} -> $path"
}

Get-Process -Name RemyMaster -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force }
$p = Start-Process -FilePath "$root\RemyMaster.exe" -WorkingDirectory $root -PassThru
Start-Sleep -Milliseconds 1800
$hwnd = [W]::FindWindow("RemyMasterWnd", "RemyMaster - Ratatouille Remaster")
"launcher hwnd=$hwnd pid=$($p.Id) exited=$($p.HasExited)"
if ($hwnd -eq [IntPtr]::Zero) { "NO LAUNCHER WINDOW"; exit 1 }
[W]::SetForegroundWindow($hwnd) | Out-Null
Start-Sleep -Milliseconds 400
Shot $hwnd "$tmp\launcher_theme.png"

# click the Play button (client coords: center of rect 24,650,260,54 in the 820x862 layout)
$lp = [IntPtr]((677 -shl 16) -bor 154)
[W]::PostMessage($hwnd, 0x0201, [IntPtr]1, $lp) | Out-Null   # WM_LBUTTONDOWN
[W]::PostMessage($hwnd, 0x0202, [IntPtr]0, $lp) | Out-Null   # WM_LBUTTONUP
Start-Sleep -Seconds 7
$ov = Get-Process -Name overlay -ErrorAction SilentlyContinue | Select-Object -First 1
if ($ov) { "overlay RUNNING pid=$($ov.Id) title='$($ov.MainWindowTitle)' ws=$([math]::Round($ov.WorkingSet64/1MB))MB" } else { "overlay NOT RUNNING" }
"== log tail"; Get-Content -LiteralPath "$root\remymaster.log" -ErrorAction SilentlyContinue | Select-Object -Last 5
Shot $hwnd "$tmp\launcher_theme2.png"

if ($ov) { Stop-Process -Id $ov.Id -Force -ErrorAction SilentlyContinue }
Start-Sleep -Milliseconds 900
[W]::PostMessage($hwnd, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero) | Out-Null
Start-Sleep -Milliseconds 700
if (-not $p.HasExited) { [W]::PostMessage($hwnd, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero) | Out-Null; Start-Sleep -Milliseconds 500 }
"launcher exited after close: $($p.HasExited)"
"== ini"; ((Get-Content -LiteralPath "$root\remymaster.ini" | Where-Object { $_ -match '^[a-z_]+=' }) -join ' ')
