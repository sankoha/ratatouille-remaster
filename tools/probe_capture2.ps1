param([int]$WaitMs = 12000, [string]$Shot = "C:\Users\ICY\AppData\Local\Temp\opencode\pw.png", [switch]$Keep)
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices;
public class PW2 {
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
  [DllImport("user32.dll")] public static extern bool BringWindowToTop(IntPtr h);
  [DllImport("user32.dll")] public static extern bool AttachThreadInput(uint a, uint b, bool f);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder sb, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, StringBuilder sb, int n);
  [DllImport("kernel32.dll")] public static extern uint GetCurrentThreadId();
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint flags);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("dwmapi.dll")] public static extern int DwmGetWindowAttribute(IntPtr h, int attr, out int val, int size);
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  public static string Info(IntPtr h) {
    if (h == IntPtr.Zero) return "(null)";
    var t = new StringBuilder(160); var c = new StringBuilder(64);
    GetWindowText(h, t, 160); GetClassName(h, c, 64);
    uint pid; GetWindowThreadProcessId(h, out pid);
    return "'" + t + "' class=" + c + " pid=" + pid;
  }
  public static void Focus(IntPtr h) {
    IntPtr fg = GetForegroundWindow(); uint dummy = 0;
    uint fgt = fg == IntPtr.Zero ? 0 : GetWindowThreadProcessId(fg, out dummy);
    uint cur = GetCurrentThreadId();
    if (fgt != 0) AttachThreadInput(cur, fgt, true);
    ShowWindow(h, 9); BringWindowToTop(h); SetForegroundWindow(h);
    if (fgt != 0) AttachThreadInput(cur, fgt, false);
  }
}
"@
[PW2]::SetProcessDPIAware() | Out-Null
$root = "G:\Games\Ratatouille"
Get-Process -Name overlay,RemyMaster -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force }
Start-Sleep -Milliseconds 600
$p = Start-Process -FilePath "$root\RemyMaster.exe" -WorkingDirectory $root -PassThru
Start-Sleep -Milliseconds 1800
$h = [PW2]::FindWindow("RemyMasterWnd", "RemyMaster - Ratatouille Remaster")
[PW2]::Focus($h) | Out-Null
Start-Sleep -Milliseconds 300
$lp = [IntPtr]((677 -shl 16) -bor 154)
[PW2]::PostMessage($h, 0x0201, [IntPtr]1, $lp) | Out-Null
[PW2]::PostMessage($h, 0x0202, [IntPtr]0, $lp) | Out-Null
$ov = $null
$deadline = (Get-Date).AddSeconds(15)
while ((Get-Date) -lt $deadline) { $ov = Get-Process -Name overlay -ErrorAction SilentlyContinue | Select-Object -First 1; if ($ov) { break }; Start-Sleep -Milliseconds 200 }
if (-not $ov) { "overlay did not start"; exit 1 }
"overlay pid=$($ov.Id)"
Start-Sleep -Milliseconds $WaitMs
$ov.Refresh()
$gh = [PW2]::FindWindow("SDK", "Ratatouille")
"game hwnd=$gh visible=$([PW2]::IsWindowVisible($gh)) fg=" + [PW2]::Info([PW2]::GetForegroundWindow())
$r = New-Object PW2+RECT
[PW2]::GetWindowRect($gh, [ref]$r) | Out-Null
$w = $r.R - $r.L; $hh = $r.B - $r.T
"rect=($($r.L),$($r.T)) ${w}x${hh}"
# PrintWindow capture
$bmp = New-Object System.Drawing.Bitmap $w, $hh
$g = [System.Drawing.Graphics]::FromImage($bmp)
$hdc = $g.GetHdc()
$ok = [PW2]::PrintWindow($gh, $hdc, 2)
$g.ReleaseHdc($hdc); $g.Dispose()
$bmp.Save($Shot, [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
"PrintWindow(2) ok=$ok -> $Shot"
# sample some pixels of PrintWindow result
$b2 = New-Object System.Drawing.Bitmap $Shot
foreach ($pt in @(@(100,100), @(1720,600), @(1720,1200), @(3000,1300))) { $c = $b2.GetPixel($pt[0], $pt[1]); "  px $($pt[0]),$($pt[1]) = $($c.R),$($c.G),$($c.B)" }
$b2.Dispose()
if (-not $Keep) { Get-Process -Name overlay,RemyMaster -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force } }
