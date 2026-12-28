param([int]$WaitMs = 10000, [string]$Shot = "C:\Users\ICY\AppData\Local\Temp\opencode\plain.png")
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices;
public class PP {
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint flags);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool BringWindowToTop(IntPtr h);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
}
"@
[PP]::SetProcessDPIAware() | Out-Null
Get-Process -Name overlay,RemyMaster -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force }
Start-Sleep -Milliseconds 500
$p = Start-Process -FilePath "G:\Games\Ratatouille\Rat\overlay.exe" -WorkingDirectory "G:\Games\Ratatouille\Rat" -PassThru
"plain overlay pid=$($p.Id)"
Start-Sleep -Milliseconds $WaitMs
$p.Refresh()
"exited=$($p.HasExited) title='$($p.MainWindowTitle)'"
$gh = [PP]::FindWindow("SDK", "Ratatouille")
"game hwnd=$gh visible=$([PP]::IsWindowVisible($gh))"
if ($gh -ne [IntPtr]::Zero) {
  $r = New-Object PP+RECT
  [PP]::GetWindowRect($gh, [ref]$r) | Out-Null
  $w = $r.R - $r.L; $hh = $r.B - $r.T
  "rect=($($r.L),$($r.T)) ${w}x${hh}"
  [PP]::ShowWindow($gh, 9) | Out-Null; [PP]::BringWindowToTop($gh) | Out-Null; [PP]::SetForegroundWindow($gh) | Out-Null
  Start-Sleep -Milliseconds 800
  "fg is game: " + ([PP]::GetForegroundWindow() -eq $gh) + " fg=" + [PP]::GetForegroundWindow()
  $bmp = New-Object System.Drawing.Bitmap $w, $hh
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen($r.L, $r.T, 0, 0, (New-Object System.Drawing.Size $w, $hh))
  $g.Dispose()
  $bmp.Save($Shot, [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
  $b2 = New-Object System.Drawing.Bitmap $Shot
  foreach ($pt in @(@(100,100), @([int]($w/2),[int]($hh/4)), @([int]($w/2),[int]($hh/2)), @([int]($w/2),[int]($hh*0.8)))) { $c = $b2.GetPixel($pt[0], $pt[1]); "  CopyFromScreen px $($pt[0]),$($pt[1]) = $($c.R),$($c.G),$($c.B)" }
  $b2.Dispose()
  $bmp = New-Object System.Drawing.Bitmap $w, $hh
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $hdc = $g.GetHdc()
  $ok = [PP]::PrintWindow($gh, $hdc, 2)
  $g.ReleaseHdc($hdc); $g.Dispose()
  $bmp.Save($Shot, [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
  "PrintWindow ok=$ok -> $Shot"
  $b2 = New-Object System.Drawing.Bitmap $Shot
  foreach ($pt in @(@(100,100), @([int]($w/2),[int]($hh/4)), @([int]($w/2),[int]($hh/2)), @([int]($w/2),[int]($hh*0.8)))) { $c = $b2.GetPixel($pt[0], $pt[1]); "  px $($pt[0]),$($pt[1]) = $($c.R),$($c.G),$($c.B)" }
  $b2.Dispose()
}
Get-Process -Name overlay,RemyMaster -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force }
