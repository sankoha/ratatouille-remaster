param([int]$WaitMs = 9000, [string]$Shot = "")
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Text;
using System.Runtime.InteropServices;
public class PW {
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindowEx(IntPtr parent, IntPtr after, string cls, string title);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern IntPtr GetDesktopWindow();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, StringBuilder sb, int n);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  [StructLayout(LayoutKind.Sequential)] public struct POINT { public int X, Y; }
  public delegate bool EnumProc(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr l);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  public static System.Collections.Generic.List<string> Wins(uint targetPid) {
    var res = new System.Collections.Generic.List<string>();
    EnumWindows((h, l) => {
      uint p; GetWindowThreadProcessId(h, out p);
      if (p == targetPid) {
        var sb = new StringBuilder(256); GetClassName(h, sb, 256);
        RECT wr, cr; GetWindowRect(h, out wr); GetClientRect(h, out cr);
        POINT cp = new POINT(); ClientToScreen(h, ref cp);
        res.Add(string.Format("hwnd={0} class='{1}' vis={2} win=({3},{4}) {5}x{6} client=({7},{8}) {9}x{10}",
          h, sb, IsWindowVisible(h), wr.L, wr.T, wr.R-wr.L, wr.B-wr.T, cp.X, cp.Y, cr.R, cr.B));
      }
      return true;
    }, IntPtr.Zero);
    return res;
  }
}
"@
[PW]::SetProcessDPIAware() | Out-Null
$root = "G:\Games\Ratatouille"
$tmp = "C:\Users\ICY\AppData\Local\Temp\opencode"

Get-Process -Name overlay,RemyMaster -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force }
Start-Sleep -Milliseconds 500
$p = Start-Process -FilePath "$root\RemyMaster.exe" -WorkingDirectory $root -PassThru
Start-Sleep -Milliseconds 1700
$h = [PW]::FindWindow("RemyMasterWnd", "RemyMaster - Ratatouille Remaster")
"launcher hwnd=$h"
if ($h -ne [IntPtr]::Zero) {
  $lp = [IntPtr]((615 -shl 16) -bor 154)   # Play button center
  [PW]::PostMessage($h, 0x0201, [IntPtr]1, $lp) | Out-Null
  [PW]::PostMessage($h, 0x0202, [IntPtr]0, $lp) | Out-Null
}
$deadline = (Get-Date).AddSeconds($WaitMs / 1000.0)
$ov = $null
while ((Get-Date) -lt $deadline) {
  $ov = Get-Process -Name overlay -ErrorAction SilentlyContinue | Select-Object -First 1
  if ($ov) { break }
  Start-Sleep -Milliseconds 250
}
if (-not $ov) { "overlay did not start"; exit 1 }
Start-Sleep -Milliseconds 2500
$ov.Refresh()
"overlay pid=$($ov.Id) title='$($ov.MainWindowTitle)'"
foreach ($line in [PW]::Wins([uint32]$ov.Id)) { $line }
$fg = [PW]::GetForegroundWindow(); "foreground hwnd=$fg"
Get-Content -LiteralPath "$root\remymaster.log" | Select-Object -Last 3
if ($Shot) {
  $r = New-Object PW+RECT
  [PW]::GetWindowRect($ov.MainWindowHandle, [ref]$r) | Out-Null
  $w = $r.R - $r.L; $hh = $r.B - $r.T
  $bmp = New-Object System.Drawing.Bitmap $w, $hh
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen($r.L, $r.T, 0, 0, (New-Object System.Drawing.Size $w, $hh))
  $g.Dispose()
  $bmp.Save($Shot, [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
  "shot ${w}x${hh} -> $Shot"
}

