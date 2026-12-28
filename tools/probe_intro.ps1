param([string]$Prefix = "C:\Users\ICY\AppData\Local\Temp\opencode\gi", [int]$EveryMs = 1500, [int]$Count = 14)
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;
public class GI {
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool BringWindowToTop(IntPtr h);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint flags);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll")] public static extern bool AttachThreadInput(uint a, uint b, bool f);
  [DllImport("kernel32.dll")] public static extern uint GetCurrentThreadId();
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  public static bool ForceForeground(IntPtr h) {
    uint pid; uint fgThread = GetWindowThreadProcessId(GetForegroundWindow(), out pid);
    uint cur = GetCurrentThreadId();
    AttachThreadInput(cur, fgThread, true);
    ShowWindow(h, 9); BringWindowToTop(h); SetForegroundWindow(h);
    AttachThreadInput(cur, fgThread, false);
    return GetForegroundWindow() == h;
  }
  delegate bool EnumProc(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc cb, IntPtr l);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder sb, int n);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  public static IntPtr FindGameWindow(uint targetPid) {
    IntPtr found = IntPtr.Zero;
    EnumWindows((h, l) => {
      uint p; GetWindowThreadProcessId(h, out p);
      if (p == targetPid && IsWindowVisible(h)) {
        var sb = new StringBuilder(64); GetClassName(h, sb, 64);
        if (sb.ToString() == "SDK") { found = h; return false; }
      }
      return true;
    }, IntPtr.Zero);
    return found;
  }
}
"@
[GI]::SetProcessDPIAware() | Out-Null
$root = "G:\Games\Ratatouille"
Get-Process -Name overlay,RemyMaster -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force }
Start-Sleep -Milliseconds 500
$p = Start-Process -FilePath "$root\RemyMaster.exe" -WorkingDirectory $root -PassThru
Start-Sleep -Milliseconds 1800
$h = [GI]::FindWindow("RemyMasterWnd", "RemyMaster - Ratatouille Remaster")
if ($h -eq [IntPtr]::Zero) { "launcher window not found"; exit 1 }
$lp = [IntPtr]((615 -shl 16) -bor 154)
[GI]::PostMessage($h, 0x0201, [IntPtr]1, $lp) | Out-Null
[GI]::PostMessage($h, 0x0202, [IntPtr]0, $lp) | Out-Null
$ov = $null
$deadline = (Get-Date).AddSeconds(15)
while ((Get-Date) -lt $deadline) { $ov = Get-Process -Name overlay -ErrorAction SilentlyContinue | Select-Object -First 1; if ($ov) { break }; Start-Sleep -Milliseconds 200 }
if (-not $ov) { "overlay did not start"; exit 1 }
"overlay pid=$($ov.Id)"
for ($i = 0; $i -lt $Count; $i++) {
  Start-Sleep -Milliseconds $EveryMs
  $hw = [GI]::FindGameWindow([uint32]$ov.Id)
  if ($hw -eq [IntPtr]::Zero) { "f$i : no SDK window"; continue }
  $fg = [GI]::ForceForeground($hw)
  Start-Sleep -Milliseconds 120
  $fg2 = ([GI]::GetForegroundWindow() -eq $hw)
  if (-not $fg2) { "f$i : not foreground, skipped"; continue }
  $r = New-Object GI+RECT; [GI]::GetWindowRect($hw, [ref]$r) | Out-Null
  $w = $r.R - $r.L; $hh = $r.B - $r.T
  $bmp = New-Object System.Drawing.Bitmap $w, $hh
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen($r.L, $r.T, 0, 0, (New-Object System.Drawing.Size $w, $hh))
  $g.Dispose()
  $path = "$Prefix`_$i.png"
  $bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
  "f$i : win=($($r.L),$($r.T)) ${w}x${hh} -> $path"
}
