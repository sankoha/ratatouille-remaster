# Launches the game through the launcher without touching focus afterwards and
# reports which window owns the foreground, to verify the hook's focus fix.
Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices;
public class FC {
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder sb, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, StringBuilder sb, int n);
  [DllImport("user32.dll")] public static extern bool GetCursorPos(out POINT p);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
  [DllImport("user32.dll")] public static extern bool BringWindowToTop(IntPtr h);
  [DllImport("user32.dll")] public static extern bool AttachThreadInput(uint a, uint b, bool f);
  [DllImport("kernel32.dll")] public static extern uint GetCurrentThreadId();
  public static void Focus(IntPtr h) {
    IntPtr fg = GetForegroundWindow();
    uint dummy = 0;
    uint fgt = fg == IntPtr.Zero ? 0 : GetWindowThreadProcessId(fg, out dummy);
    uint cur = GetCurrentThreadId();
    if (fgt != 0) AttachThreadInput(cur, fgt, true);
    ShowWindow(h, 9); BringWindowToTop(h); SetForegroundWindow(h);
    if (fgt != 0) AttachThreadInput(cur, fgt, false);
  }
  public struct POINT { public int X, Y; }
  public static string Info(IntPtr h) {
    var t = new StringBuilder(160); var c = new StringBuilder(64);
    GetWindowText(h, t, 160); GetClassName(h, c, 64);
    uint pid; GetWindowThreadProcessId(h, out pid);
    return "'" + t + "' class=" + c + " pid=" + pid;
  }
  public static string Fg() { return Info(GetForegroundWindow()); }
}
"@
[FC]::SetProcessDPIAware() | Out-Null
$root = "G:\Games\Ratatouille"
$procId = (Get-Process -Id $PID).Id
"before: fg=" + [FC]::Fg()
$p = Start-Process -FilePath "$root\RemyMaster.exe" -WorkingDirectory $root -PassThru
Start-Sleep -Milliseconds 1800
$h = [FC]::FindWindow("RemyMasterWnd", "RemyMaster - Ratatouille Remaster")
if ($h -eq [IntPtr]::Zero) { "launcher window not found"; exit 1 }
# simulate a real user: the launcher is the foreground window when Play is clicked
[FC]::Focus($h) | Out-Null
Start-Sleep -Milliseconds 250
"launcher focused: fg=" + [FC]::Fg()
$lp = [IntPtr]((615 -shl 16) -bor 154)
[FC]::PostMessage($h, 0x0201, [IntPtr]1, $lp) | Out-Null
[FC]::PostMessage($h, 0x0202, [IntPtr]0, $lp) | Out-Null
"clicked Play; launcher=" + [FC]::Info($h)
for ($i = 1; $i -le 8; $i++) {
  Start-Sleep -Seconds 2
  $ov = Get-Process -Name overlay -ErrorAction SilentlyContinue | Select-Object -First 1
  "t=$($i*2)s overlay=$($ov.Id) fg=" + [FC]::Fg()
}
Get-Process -Name overlay,RemyMaster -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force }
