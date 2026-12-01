$ErrorActionPreference = 'Continue'
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class WinCap {
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint flags);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  public struct RECT { public int Left, Top, Right, Bottom; }
}
"@
$out = 'E:\work\redbook-glut-cmake\shots'
New-Item -ItemType Directory -Force $out | Out-Null
$prog = New-Object System.Collections.Generic.List[string]
foreach ($name in Get-Content 'E:\work\redbook-glut-cmake\samples.txt') {
  $exe = "E:\work\redbook-glut-cmake\build\Release\$name.exe"
  if (-not (Test-Path $exe)) { $prog.Add("$name NOEXE"); continue }
  $p = Start-Process $exe -PassThru
  Start-Sleep -Seconds 2
  $p.Refresh()
  $h = $p.MainWindowHandle
  if ($h -eq 0) { $prog.Add("$name NOWINDOW"); Stop-Process $p -Force -ErrorAction SilentlyContinue; continue }
  [WinCap]::SetForegroundWindow($h) | Out-Null
  Start-Sleep -Milliseconds 300
  $r = New-Object WinCap+RECT
  [WinCap]::GetWindowRect($h, [ref]$r) | Out-Null
  $w = $r.Right - $r.Left; $ht = $r.Bottom - $r.Top
  if ($w -le 0 -or $ht -le 0) { $prog.Add("$name BADRECT"); Stop-Process $p -Force -ErrorAction SilentlyContinue; continue }
  $bmp = New-Object System.Drawing.Bitmap $w, $ht
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $dc = $g.GetHdc()
  $ok = [WinCap]::PrintWindow($h, $dc, 2)
  $g.ReleaseHdc($dc); $g.Dispose()
  $bmp.Save("$out\$name.png", [System.Drawing.Imaging.ImageFormat]::Png)
  $bmp.Dispose()
  $prog.Add("$name pw=$ok ${w}x${ht}")
  Stop-Process $p -Force -ErrorAction SilentlyContinue
  Start-Sleep -Milliseconds 300
}
$prog | Out-File -Encoding ascii 'E:\work\redbook-glut-cmake\shots-progress.txt'
'ALLDONE' | Out-File -Encoding ascii -Append 'E:\work\redbook-glut-cmake\shots-progress.txt'
