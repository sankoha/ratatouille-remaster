param([string]$Prefix = "C:\Users\ICY\AppData\Local\Temp\opencode\intro", [int]$EveryMs = 2000, [int]$Count = 10, [switch]$NoLaunch)
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Text;
using System.Runtime.InteropServices;
public class PW {
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
}
"@
[PW]::SetProcessDPIAware() | Out-Null
$root = "G:\Games\Ratatouille"
if (-not $NoLaunch) {
  Get-Process -Name overlay,RemyMaster -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force }
  Start-Sleep -Milliseconds 500
  $p = Start-Process -FilePath "$root\RemyMaster.exe" -WorkingDirectory $root -PassThru
  Start-Sleep -Milliseconds 1800
  $h = [PW]::FindWindow("RemyMasterWnd", "RemyMaster - Ratatouille Remaster")
  if ($h -ne [IntPtr]::Zero) {
    $lp = [IntPtr]((582 -shl 16) -bor 143)
    [PW]::PostMessage($h, 0x0201, [IntPtr]1, $lp) | Out-Null
    [PW]::PostMessage($h, 0x0202, [IntPtr]0, $lp) | Out-Null
  } else { "launcher window not found" }
}
$deadline = (Get-Date).AddSeconds(15)
$ov = $null
while ((Get-Date) -lt $deadline) {
  $ov = Get-Process -Name overlay -ErrorAction SilentlyContinue | Select-Object -First 1
  if ($ov) { break }
  Start-Sleep -Milliseconds 200
}
if (-not $ov) { "overlay did not start"; exit 1 }
for ($i = 0; $i -lt $Count; $i++) {
  Start-Sleep -Milliseconds $EveryMs
  $ov.Refresh()
  $hw = $ov.MainWindowHandle
  if ($hw -eq [IntPtr]::Zero) { "t=$($i): no main window yet"; continue }
  [PW]::SetForegroundWindow($hw) | Out-Null
  $r = New-Object PW+RECT; [PW]::GetWindowRect($hw, [ref]$r) | Out-Null
  $cr = New-Object PW+RECT; [PW]::GetClientRect($hw, [ref]$cr) | Out-Null
  $w = $r.R - $r.L; $hh = $r.B - $r.T
  $bmp = New-Object System.Drawing.Bitmap $w, $hh
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen($r.L, $r.T, 0, 0, (New-Object System.Drawing.Size $w, $hh))
  $g.Dispose()
  $path = "$Prefix`_$i.png"
  $bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
  "shot $i : win=($($r.L),$($r.T)) ${w}x${hh} client=$($cr.R)x$($cr.B) fg=$([PW]::GetForegroundWindow() -eq $hw)"
}
