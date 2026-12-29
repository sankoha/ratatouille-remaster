# Probe driver that reads frames from the hook's back-buffer dump (bbdump_dir
# in remymaster.ini) instead of the desktop, so it works with the monitor off.
param([string]$Prefix = "C:\Users\ICY\AppData\Local\Temp\opencode\bb", [int]$Steps = 24, [int]$EveryMs = 600,
      [string]$Plan = "13:E", [string]$BbDir = "C:\Users\ICY\AppData\Local\Temp\opencode\bbdump", [switch]$NoLaunch, [switch]$PadSim, [string]$Cursor = "")
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Text;
using System.Runtime.InteropServices;
public class BBI {
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool BringWindowToTop(IntPtr h);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
  [DllImport("user32.dll")] public static extern bool AttachThreadInput(uint a, uint b, bool f);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder sb, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, StringBuilder sb, int n);
  [DllImport("kernel32.dll")] public static extern uint GetCurrentThreadId();
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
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
  [StructLayout(LayoutKind.Sequential)] public struct MOUSEINPUT { public int dx, dy; public uint mouseData, dwFlags, time; public IntPtr dwExtraInfo; }
  [StructLayout(LayoutKind.Sequential)] public struct KEYBDINPUT { public ushort wVk, wScan; public uint dwFlags, time; public IntPtr dwExtraInfo; }
  [StructLayout(LayoutKind.Explicit)] public struct INPUTUNION { [FieldOffset(0)] public MOUSEINPUT mi; [FieldOffset(0)] public KEYBDINPUT ki; }
  [StructLayout(LayoutKind.Sequential)] public struct INPUT { public uint type; public INPUTUNION u; }
  [DllImport("user32.dll", SetLastError=true)] static extern uint SendInput(uint n, INPUT[] inp, int size);
  [DllImport("user32.dll")] static extern uint MapVirtualKey(uint code, uint mapType);
  public static uint Key(ushort vk, bool down) {
    INPUT[] a = new INPUT[1]; a[0].type = 1;
    a[0].u.ki.wVk = 0; a[0].u.ki.wScan = (ushort)(MapVirtualKey(vk, 0) & 0xFF);
    uint flags = 0x0008u | (down ? 0u : 2u);
    if ((vk >= 0x21 && vk <= 0x28) || vk == 0x2D || vk == 0x2E) flags |= 1u;
    a[0].u.ki.dwFlags = flags; a[0].u.ki.time = 0;
    return SendInput(1, a, Marshal.SizeOf(typeof(INPUT)));
  }
  public static uint KeyTap(ushort vk, int holdMs) {
    uint r1 = Key(vk, true); System.Threading.Thread.Sleep(holdMs); uint r2 = Key(vk, false); return r1 + (r2 << 8);
  }
  public static uint MouseButton(uint flag) {
    INPUT[] a = new INPUT[1]; a[0].type = 0; a[0].u.mi.dwFlags = flag;
    return SendInput(1, a, Marshal.SizeOf(typeof(INPUT)));
  }
}
"@
[BBI]::SetProcessDPIAware() | Out-Null
$root = "G:\Games\Ratatouille"
$env:REMYMASTER_BBDUMP = $BbDir
if ($PadSim) { $env:REMYMASTER_PAD_SIM = "1" } else { Remove-Item Env:REMYMASTER_PAD_SIM -ErrorAction SilentlyContinue }
if (-not $NoLaunch) {
  Get-Process -Name overlay,RemyMaster -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force }
  Start-Sleep -Milliseconds 500
  $p = Start-Process -FilePath "$root\RemyMaster.exe" -WorkingDirectory $root -PassThru
  Start-Sleep -Milliseconds 1800
  $h = [BBI]::FindWindow("RemyMasterWnd", "RemyMaster - Ratatouille Remaster")
  if ($h -eq [IntPtr]::Zero) { "launcher window not found"; exit 1 }
  [BBI]::Focus($h) | Out-Null
  Start-Sleep -Milliseconds 250
  if ($Cursor -match '^(-?\d+),(-?\d+)$') { [BBI]::SetCursorPos([int]$Matches[1], [int]$Matches[2]) | Out-Null; Start-Sleep -Milliseconds 100 }
  $lp = [IntPtr]((677 -shl 16) -bor 154)
  [BBI]::PostMessage($h, 0x0201, [IntPtr]1, $lp) | Out-Null
  [BBI]::PostMessage($h, 0x0202, [IntPtr]0, $lp) | Out-Null
  $ov = $null
  $deadline = (Get-Date).AddSeconds(15)
  while ((Get-Date) -lt $deadline) { $ov = Get-Process -Name overlay -ErrorAction SilentlyContinue | Select-Object -First 1; if ($ov) { break }; Start-Sleep -Milliseconds 200 }
  if (-not $ov) { "overlay did not start"; exit 1 }
  "overlay pid=$($ov.Id)"
}
Get-ChildItem $BbDir -Filter "shot_*.bmp" -ErrorAction SilentlyContinue | Remove-Item -Force -ErrorAction SilentlyContinue
Remove-Item "$BbDir\trigger" -Force -ErrorAction SilentlyContinue
$trig = "$BbDir\trigger"
$prevSig = $null
for ($i = 0; $i -lt $Steps; $i++) {
  Start-Sleep -Milliseconds $EveryMs
  $note = ""
  foreach ($act in $Plan.Split(',')) {
    $parts = $act.Trim().Split(':')
    if ($parts.Count -ne 2 -or [int]$parts[0] -ne $i) { continue }
    $k = $parts[1].ToUpper()
    if ($k -eq 'E') { $note = "ENTER"; [BBI]::KeyTap(0x0D, 80) | Out-Null }
    elseif ($k -eq 'SP') { $note = "SPACE"; [BBI]::KeyTap(0x20, 80) | Out-Null }
    elseif ($k -eq 'D') { $note = "DOWN"; [BBI]::KeyTap(0x28, 80) | Out-Null }
    elseif ($k -eq 'U') { $note = "UP"; [BBI]::KeyTap(0x26, 80) | Out-Null }
    elseif ($k -eq 'L') { $note = "LEFT"; [BBI]::KeyTap(0x25, 80) | Out-Null }
    elseif ($k -eq 'R') { $note = "RIGHT"; [BBI]::KeyTap(0x27, 80) | Out-Null }
    elseif ($k -eq 'ESC') { $note = "ESC"; [BBI]::KeyTap(0x1B, 80) | Out-Null }
    elseif ($k -eq 'BS') { $note = "BKSP"; [BBI]::KeyTap(0x08, 80) | Out-Null }
    elseif ($k -match '^[A-Z0-9]$') { $note = $k; [BBI]::KeyTap([uint16][int][char]$k, 80) | Out-Null }
    elseif ($k -eq 'CLK') { $note = "LCLICK"; [BBI]::MouseButton(2) | Out-Null; Start-Sleep -Milliseconds 60; [BBI]::MouseButton(4) | Out-Null }
  }
  Set-Content -Path $trig -Value "1" -Encoding Ascii
  $shot = $null
  for ($w = 0; $w -lt 30; $w++) {
    Start-Sleep -Milliseconds 25
    $shot = Get-ChildItem $BbDir -Filter "shot_*.bmp" -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | Select-Object -Last 1
    if ($shot -and -not (Test-Path $trig)) { Start-Sleep -Milliseconds 50; break }
  }
  Remove-Item $trig -Force -ErrorAction SilentlyContinue
  if (-not $shot) { "{0,2}: no shot ({1})" -f $i, $note; continue }
  $bmp = New-Object System.Drawing.Bitmap $shot.FullName
  $w = $bmp.Width; $hh = $bmp.Height
  $sb = New-Object System.Text.StringBuilder
  for ($yy = 0; $yy -lt 24; $yy++) { for ($xx = 0; $xx -lt 40; $xx++) { $c = $bmp.GetPixel([int](($xx + 0.5) * $w / 40), [int](($yy + 0.5) * $hh / 24)); [void]$sb.AppendFormat("{0:X2}{1:X2}{2:X2}", $c.R, $c.G, $c.B) } }
  $sig = $sb.ToString()
  $diff = if ($prevSig) { $d = 0; for ($k = 0; $k -lt $sig.Length; $k += 6) { if ($sig.Substring($k, 6) -ne $prevSig.Substring($k, 6)) { $d++ } }; $d } else { -1 }
  $prevSig = $sig
  $bmp.Save("$Prefix`_$i.png", [System.Drawing.Imaging.ImageFormat]::Png)
  $bmp.Dispose()
  "{0,2}: shot={1} diff={2,3} {3}" -f $i, $shot.Name, $diff, $note
}
"== log tail"
Get-Content "$root\remymaster.log" | Select-Object -Last 10
if (-not $NoLaunch) { Get-Process -Name overlay,RemyMaster -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force } }
