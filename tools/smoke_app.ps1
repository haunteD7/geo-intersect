param([string]$Root)
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System;
using System.Runtime.InteropServices;
public class AppWindow {
 [StructLayout(LayoutKind.Sequential)] public struct Rect {public int L,T,R,B;}
 [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out Rect r);
 [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
 [DllImport("user32.dll")] public static extern IntPtr SendMessage(IntPtr h,uint m,IntPtr w,IntPtr l);
}
'@
$p=Start-Process -FilePath (Join-Path $Root 'build/GeoIntersect.exe') -WorkingDirectory (Join-Path $Root 'build') -PassThru
try {
 Start-Sleep -Seconds 4
 $p.Refresh()
 if($p.HasExited){throw "App exited: $($p.ExitCode)"}
 $h=$p.MainWindowHandle
 if($h -eq 0){throw 'No application window'}
 [AppWindow]::SetForegroundWindow($h)|Out-Null
 # Interact with the Cone collapsible header and restore it.
 $point=[IntPtr]((100 -shl 16) -bor 65)
 [AppWindow]::SendMessage($h,0x201,[IntPtr]1,$point)|Out-Null
 [AppWindow]::SendMessage($h,0x202,[IntPtr]0,$point)|Out-Null
 Start-Sleep -Milliseconds 500
 [AppWindow]::SendMessage($h,0x201,[IntPtr]1,$point)|Out-Null
 [AppWindow]::SendMessage($h,0x202,[IntPtr]0,$point)|Out-Null
 Start-Sleep -Seconds 1
 $r=New-Object AppWindow+Rect
 [AppWindow]::GetWindowRect($h,[ref]$r)|Out-Null
 $bmp=New-Object System.Drawing.Bitmap(($r.R-$r.L),($r.B-$r.T))
 $g=[System.Drawing.Graphics]::FromImage($bmp)
 $g.CopyFromScreen($r.L,$r.T,0,0,$bmp.Size)
 $bmp.Save((Join-Path $Root 'build/app-smoke.png'))
 $g.Dispose();$bmp.Dispose()
 Write-Output "APP_OK window=$h screenshot=build/app-smoke.png"
 $p.CloseMainWindow()|Out-Null
 if(-not $p.WaitForExit(5000)){throw 'App did not close'}
 Write-Output "EXIT=$($p.ExitCode)"
} finally {if(-not $p.HasExited){$p.Kill()}}
