New-Item -ItemType Directory -Force out | Out-Null
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices;
public class K { [DllImport("user32.dll")] public static extern void keybd_event(byte k, byte s, uint f, UIntPtr e);
[DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
[DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint p); }
'@
function Shot($n) { $b=[System.Windows.Forms.SystemInformation]::VirtualScreen; $m=New-Object Drawing.Bitmap $b.Width,$b.Height; $g=[Drawing.Graphics]::FromImage($m); try { $g.CopyFromScreen($b.Location,[Drawing.Point]::Empty,$b.Size); $m.Save("$PWD\out\$n.png") } catch { "shot failed: $_" } }
Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion' | Select ProductName,CurrentBuild,UBR,DisplayVersion | Format-List
"arch $env:PROCESSOR_ARCHITECTURE session $((Get-Process -Id $PID).SessionId) user $(whoami)"
whoami /groups | Select-String 'Mandatory'
query session
Get-Process explorer,StartMenuExperienceHost,SearchHost,ShellHost,ShellExperienceHost -EA SilentlyContinue | Format-Table Name,Id,SessionId,StartTime
Shot 'desktop'
if (-not (Get-Process explorer -EA SilentlyContinue)) { Start-Process explorer; Start-Sleep 15; Shot 'desktop-after-explorer' }
[K]::keybd_event(0x5B,0,0,[UIntPtr]::Zero); [K]::keybd_event(0x5B,0,2,[UIntPtr]::Zero)
Start-Sleep 5
$p=0; [void][K]::GetWindowThreadProcessId([K]::GetForegroundWindow(),[ref]$p); "foreground: $((Get-Process -Id $p).Name)"
Shot 'start'
(Get-Process StartMenuExperienceHost,explorer -EA SilentlyContinue) | % { $n=$_.Name; $_.Modules | ? ModuleName -match 'Xaml|Taskbar|StartMenu|StartDocked|SystemTray' | % { "$n $($_.ModuleName) $($_.FileVersionInfo.FileVersion)" } }
