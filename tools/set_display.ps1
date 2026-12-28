param([int]$Width = 3440, [int]$Height = 1440, [int]$Refresh = 165, [switch]$List)
Add-Type @"
using System; using System.Runtime.InteropServices;
public class DispFix {
  [StructLayout(LayoutKind.Sequential, CharSet=CharSet.Ansi)]
  public struct DEVMODE {
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst=32)] public string dmDeviceName;
    public short dmSpecVersion, dmDriverVersion, dmSize, dmDriverExtra;
    public int dmFields;
    public int dmPositionX, dmPositionY, dmDisplayOrientation, dmDisplayFixedOutput;
    public short dmColor, dmDuplex, dmYResolution, dmTTOption, dmCollate;
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst=32)] public string dmFormName;
    public short dmLogPixels;
    public int dmBitsPerPel, dmPelsWidth, dmPelsHeight, dmDisplayFlags, dmDisplayFrequency;
    public int dmICMMethod, dmICMIntent, dmMediaType, dmDitherType, dmReserved1, dmReserved2, dmPanningWidth, dmPanningHeight;
  }
  [DllImport("user32.dll", CharSet=CharSet.Ansi)] public static extern bool EnumDisplaySettings(string dev, int modeNum, ref DEVMODE dm);
  [DllImport("user32.dll", CharSet=CharSet.Ansi)] public static extern int ChangeDisplaySettingsEx(string dev, ref DEVMODE dm, IntPtr hwnd, int flags, IntPtr lp);
  public static DEVMODE New() { DEVMODE dm = new DEVMODE(); dm.dmSize = (short)Marshal.SizeOf(typeof(DEVMODE)); return dm; }
  public static string Current() { DEVMODE dm = New(); EnumDisplaySettings(null, -1, ref dm); return dm.dmPelsWidth + "x" + dm.dmPelsHeight + "@" + dm.dmDisplayFrequency; }
  public static string All() {
    var sb = new System.Text.StringBuilder(); var seen = new System.Collections.Generic.HashSet<string>();
    for (int i = 0; i < 2000; i++) { DEVMODE dm = New(); if (!EnumDisplaySettings(null, i, ref dm)) break;
      string k = dm.dmPelsWidth + "x" + dm.dmPelsHeight + "@" + dm.dmDisplayFrequency + " " + dm.dmBitsPerPel + "bpp";
      if (seen.Add(k)) sb.AppendLine(k); }
    return sb.ToString();
  }
  public static int Set(int w, int h, int hz) {
    DEVMODE best = New(); bool found = false;
    for (int i = 0; i < 2000; i++) {
      DEVMODE dm = New(); if (!EnumDisplaySettings(null, i, ref dm)) break;
      if (dm.dmPelsWidth == w && dm.dmPelsHeight == h && dm.dmBitsPerPel == 32) {
        if (!found || dm.dmDisplayFrequency == hz) { best = dm; found = true; }
      }
    }
    if (!found) return -99;
    best.dmFields = 0x80000 | 0x100000 | 0x400000;
    return ChangeDisplaySettingsEx(null, ref best, IntPtr.Zero, 0x1 | 0x4, IntPtr.Zero);
  }
}
"@
if ($List) { [DispFix]::Current(); [DispFix]::All(); exit 0 }
"current: " + [DispFix]::Current()
$r = [DispFix]::Set($Width, $Height, $Refresh)
"ChangeDisplaySettingsEx -> $r"
"now:     " + [DispFix]::Current()
