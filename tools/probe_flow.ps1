# End-to-end input test: launch through the launcher (launcher focused before
# Play, like a real user), do NOT force focus afterwards, wait for the game
# window to become foreground on its own, then send real keyboard/mouse events
# with SendInput (only while the game window is foreground) and capture frames
# to see whether the game reacts.
param([string]$Prefix = "C:\Users\ICY\AppData\Local\Temp\opencode\flow", [int]$Steps = 30, [int]$EveryMs = 600, [string]$Plan = "13:E")
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Text;
using System.Runtime.InteropServices;
public class INP {
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool BringWindowToTop(IntPtr h);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
  [DllImport("user32.dll")] public static extern bool AttachThreadInput(uint a, uint b, bool f);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder sb, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, StringBuilder sb, int n);
  [DllImport("user32.dll")] public static extern bool GetCursorPos(out POINT p);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("kernel32.dll")] public static extern uint GetCurrentThreadId();
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  [StructLayout(LayoutKind.Sequential)] public struct POINT { public int X, Y; }
  public static string Info(IntPtr h) {
    if (h == IntPtr.Zero) return "(null)";
    var t = new StringBuilder(160); var c = new StringBuilder(64);
    GetWindowText(h, t, 160); GetClassName(h, c, 64);
    uint pid; GetWindowThreadProcessId(h, out pid);
    return "'" + t + "' class=" + c + " pid=" + pid;
  }
  public static string Fg() { return Info(GetForegroundWindow()); }
  public static void Focus(IntPtr h) {
    IntPtr fg = GetForegroundWindow(); uint dummy = 0;
    uint fgt = fg == IntPtr.Zero ? 0 : GetWindowThreadProcessId(fg, out dummy);
    uint cur = GetCurrentThreadId();
    if (fgt != 0) AttachThreadInput(cur, fgt, true);
    ShowWindow(h, 9); BringWindowToTop(h); SetForegroundWindow(h);
    if (fgt != 0) AttachThreadInput(cur, fgt, false);
  }
  [StructLayout(LayoutKind.Sequential)] public struct MOUSEINPUT { public int dx, dy; public uint mouseData, dwFlags, time; public IntPtr dwExtraInfo; }
  [StructLayout(LayoutKind.Sequential)] public struct KEYBDINPUT { public ushort wVk, wScan; public uint dwFlags, time; public IntPtr dwExtraInfo; }
  [StructLayout(LayoutKind.Explicit)] public struct INPUTUNION { [FieldOffset(0)] public MOUSEINPUT mi; [FieldOffset(0)] public KEYBDINPUT ki; }
  [StructLayout(LayoutKind.Sequential)] public struct INPUT { public uint type; public INPUTUNION u; }
  [DllImport("user32.dll", SetLastError=true)] static extern uint SendInput(uint n, INPUT[] inp, int size);
  [DllImport("user32.dll")] static extern uint MapVirtualKey(uint code, uint mapType);
  // Send real scan codes (KEYEVENTF_SCANCODE) so DirectInput sees them: with
  // wVk only and wScan=0, DInput receives DIK 0x00 instead of the key.
  public static uint Key(ushort vk, bool down) {
    INPUT[] a = new INPUT[1]; a[0].type = 1;
    a[0].u.ki.wVk = 0; a[0].u.ki.wScan = (ushort)(MapVirtualKey(vk, 0) & 0xFF);
    uint flags = 0x0008u | (down ? 0u : 2u);
    if ((vk >= 0x21 && vk <= 0x28) || vk == 0x2D || vk == 0x2E) flags |= 1u; // extended
    a[0].u.ki.dwFlags = flags; a[0].u.ki.time = 0;
    return SendInput(1, a, Marshal.SizeOf(typeof(INPUT)));
  }
  public static uint KeyTap(ushort vk, int holdMs) {
    uint r1 = Key(vk, true); System.Threading.Thread.Sleep(holdMs); uint r2 = Key(vk, false); return r1 + (r2 << 8);
  }
  public static uint MouseMove(int dx, int dy) {
    INPUT[] a = new INPUT[1]; a[0].type = 0; a[0].u.mi.dx = dx; a[0].u.mi.dy = dy; a[0].u.mi.dwFlags = 1; // MOUSEEVENTF_MOVE relative
    return SendInput(1, a, Marshal.SizeOf(typeof(INPUT)));
  }
  public static uint MouseButton(uint flag) {
    INPUT[] a = new INPUT[1]; a[0].type = 0; a[0].u.mi.dwFlags = flag;
    return SendInput(1, a, Marshal.SizeOf(typeof(INPUT)));
  }
}
"@
[INP]::SetProcessDPIAware() | Out-Null
$root = "G:\Games\Ratatouille"
Get-Process -Name overlay,RemyMaster -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force }
Start-Sleep -Milliseconds 500
$p = Start-Process -FilePath "$root\RemyMaster.exe" -WorkingDirectory $root -PassThru
Start-Sleep -Milliseconds 1800
$h = [INP]::FindWindow("RemyMasterWnd", "RemyMaster - Ratatouille Remaster")
if ($h -eq [IntPtr]::Zero) { "launcher window not found"; exit 1 }
[INP]::Focus($h) | Out-Null
Start-Sleep -Milliseconds 250
"launcher focused: fg=" + [INP]::Fg()
$lp = [IntPtr]((677 -shl 16) -bor 154)
[INP]::PostMessage($h, 0x0201, [IntPtr]1, $lp) | Out-Null
[INP]::PostMessage($h, 0x0202, [IntPtr]0, $lp) | Out-Null
$ov = $null
$deadline = (Get-Date).AddSeconds(15)
while ((Get-Date) -lt $deadline) { $ov = Get-Process -Name overlay -ErrorAction SilentlyContinue | Select-Object -First 1; if ($ov) { break }; Start-Sleep -Milliseconds 200 }
if (-not $ov) { "overlay did not start"; exit 1 }
"overlay pid=$($ov.Id)"
$ovPid = [uint32]$ov.Id
$script:sentLog = @()
$prevSig = $null
for ($i = 0; $i -lt $Steps; $i++) {
  Start-Sleep -Milliseconds $EveryMs
  $fgH = [INP]::GetForegroundWindow()
  $fgTxt = [INP]::Fg()
  $isGame = $false
  if ($fgH -ne [IntPtr]::Zero) { [uint32]$dummy = 0; [INP]::GetWindowThreadProcessId($fgH, [ref]$dummy) | Out-Null; $isGame = ($dummy -eq $ovPid) }
  # capture the game window (it is topmost; only capture when it is the foreground window or covers the screen)
  $r = New-Object INP+RECT
  $gh = [INP]::FindWindow("SDK", "Ratatouille")
  if ($gh -eq [IntPtr]::Zero) { "$i : no SDK window fg=$fgTxt"; continue }
  [INP]::GetWindowRect($gh, [ref]$r) | Out-Null
  $w = $r.R - $r.L; $hh = $r.B - $r.T
  $bmp = New-Object System.Drawing.Bitmap $w, $hh
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  if ($isGame) {
    $g.CopyFromScreen($r.L, $r.T, 0, 0, (New-Object System.Drawing.Size $w, $hh))
  }
  $g.Dispose()
  # signature: sample 40x24 grid
  $sb = New-Object System.Text.StringBuilder
  for ($yy = 0; $yy -lt 24; $yy++) { for ($xx = 0; $xx -lt 40; $xx++) { $c = $bmp.GetPixel([int](($xx + 0.5) * $w / 40), [int](($yy + 0.5) * $hh / 24)); [void]$sb.AppendFormat("{0:X2}{1:X2}{2:X2}", $c.R, $c.G, $c.B) } }
  $sig = $sb.ToString()
  $diff = if ($prevSig) { $d = 0; for ($k = 0; $k -lt $sig.Length; $k += 6) { if ($sig.Substring($k, 6) -ne $prevSig.Substring($k, 6)) { $d++ } }; $d } else { -1 }
  $prevSig = $sig
  if ($isGame -and $i -ge 4) { $bmp.Save("$Prefix`_$i.png", [System.Drawing.Imaging.ImageFormat]::Png) }
  $bmp.Dispose()
  $note = ""
  $cursor = New-Object INP+POINT; [INP]::GetCursorPos([ref]$cursor) | Out-Null
  if ($isGame) {
    foreach ($act in $Plan.Split(',')) {
      $parts = $act.Trim().Split(':')
      if ($parts.Count -ne 2 -or [int]$parts[0] -ne $i) { continue }
      $k = $parts[1].ToUpper()
      if ($k -eq 'E') { $note = "ENTER"; [INP]::KeyTap(0x0D, 80) | Out-Null }
      elseif ($k -eq 'SP') { $note = "SPACE"; [INP]::KeyTap(0x20, 80) | Out-Null }
      elseif ($k -eq 'D') { $note = "DOWN"; [INP]::KeyTap(0x28, 80) | Out-Null }
      elseif ($k -eq 'U') { $note = "UP"; [INP]::KeyTap(0x26, 80) | Out-Null }
      elseif ($k -eq 'L') { $note = "LEFT"; [INP]::KeyTap(0x25, 80) | Out-Null }
      elseif ($k -eq 'R') { $note = "RIGHT"; [INP]::KeyTap(0x27, 80) | Out-Null }
      elseif ($k -eq 'ESC') { $note = "ESC"; [INP]::KeyTap(0x1B, 80) | Out-Null }
      elseif ($k -eq 'BS') { $note = "BKSP"; [INP]::KeyTap(0x08, 80) | Out-Null }
      elseif ($k -match '^[A-Z0-9]$') { $vk = [int][char]$k; $note = $k; [INP]::KeyTap([uint16]$vk, 80) | Out-Null }
      elseif ($k -eq 'CLK') { $note = "LCLICK"; [INP]::MouseButton(2) | Out-Null; Start-Sleep -Milliseconds 60; [INP]::MouseButton(4) | Out-Null }
    }
  }
  "{0,2}: fgGame={1} diff={2,3} cursor=({3},{4}) {5} | {6}" -f $i, $isGame, $diff, $cursor.X, $cursor.Y, $note, $fgTxt.Substring(0, [Math]::Min(60, $fgTxt.Length))
}
[INP]::MouseButton(4) | Out-Null
"== log tail"
Get-Content "$root\remymaster.log" | Select-Object -Last 8
Get-Process -Name overlay,RemyMaster -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force }
