# Capture the RemyMaster launcher window contents (PrintWindow, window only -
# never the desktop) at native physical pixels.
# Starts the launcher if it is not running; closes it again unless -KeepOpen.
param([string]$Out = "C:\Users\ICY\AppData\Local\Temp\opencode\launcher_now.png", [switch]$KeepOpen)
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public class CapL {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint flags);
}
"@
[CapL]::SetProcessDPIAware() | Out-Null
$root = "G:\Games\Ratatouille"
$p = Get-Process -Name RemyMaster -ErrorAction SilentlyContinue | Select-Object -First 1
$started = $false
if (-not $p) {
  $p = Start-Process -FilePath "$root\RemyMaster.exe" -WorkingDirectory $root -PassThru
  $started = $true
  Start-Sleep -Milliseconds 1700
}
$p.Refresh(); $h = $p.MainWindowHandle
if ($h -eq [IntPtr]::Zero) { $h = [CapL]::FindWindow("RemyMasterWnd", "RemyMaster - Ratatouille Remaster") }
$r = New-Object CapL+RECT; [CapL]::GetWindowRect($h, [ref]$r) | Out-Null
$w = $r.R - $r.L; $hh = $r.B - $r.T
$bmp = New-Object System.Drawing.Bitmap $w, $hh
$g = [System.Drawing.Graphics]::FromImage($bmp); $hdc = $g.GetHdc()
$ok = [CapL]::PrintWindow($h, $hdc, 2); $g.ReleaseHdc($hdc); $g.Dispose()
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
"captured $Out ${w}x${hh} hwnd=$h started=$started printwindow=$ok"
if ($started -and -not $KeepOpen) { Stop-Process -Id $p.Id -Force }
