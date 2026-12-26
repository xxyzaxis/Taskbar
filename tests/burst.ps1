. ./tests/Common.ps1
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type -Name Flash -Namespace Win -MemberDefinition '[StructLayout(LayoutKind.Sequential)] public struct Info { public uint Size; public IntPtr Window; public uint Flags; public uint Count; public uint Timeout; } [DllImport("user32.dll")] public static extern bool FlashWindowEx(ref Info info); public static void Go(IntPtr window) { var info = new Info(); info.Size = (uint)Marshal.SizeOf(typeof(Info)); info.Window = window; info.Flags = 2; info.Count = 7; FlashWindowEx(ref info); }'
$script = @'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -Name Flash -Namespace Win -MemberDefinition '[StructLayout(LayoutKind.Sequential)] public struct Info { public uint Size; public IntPtr Window; public uint Flags; public uint Count; public uint Timeout; } [DllImport("user32.dll")] public static extern bool FlashWindowEx(ref Info info); public static void Go(IntPtr window) { var info = new Info(); info.Size = (uint)Marshal.SizeOf(typeof(Info)); info.Window = window; info.Flags = 2; info.Count = 7; FlashWindowEx(ref info); }'
$folder = $args[0]; $script:forms = @(); $timer = New-Object Windows.Forms.Timer; $timer.Interval = 30
$timer.Add_Tick({ $want = @(Get-ChildItem $folder -Name).Count; while ($script:forms.Count -lt $want) { $form = New-Object Windows.Forms.Form; $form.Text = "Window $($script:forms.Count + 1)"; $form.WindowState = 'Minimized'; $form.Show(); $script:forms += $form; [Win.Flash]::Go($form.Handle) }; while ($script:forms.Count -gt $want) { $script:forms[-1].Close(); $script:forms = @($script:forms | Select-Object -SkipLast 1) } })
$timer.Start(); [Windows.Forms.Application]::Run()
'@
Set-Content "$Out\flash-windows.ps1" $script; $wins = "$env:TEMP\wins"; [void](New-Item -ItemType Directory $wins -Force)
Prepare-Desktop
Add-Type -Name Paper -Namespace Wall -MemberDefinition '[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern bool SystemParametersInfo(int a, int b, string c, int d);'
$black = New-Object Drawing.Bitmap 64, 64; $black.Save("$Out\black.bmp", [Drawing.Imaging.ImageFormat]::Bmp); [void][Wall.Paper]::SystemParametersInfo(20, 0, (Resolve-Path "$Out\black.bmp").Path, 3)
Add-Type -ReferencedAssemblies System.Drawing.Common, System.Drawing.Primitives -TypeDefinition 'using System.Drawing; public static class Rows { public static int[] Last(Bitmap image, int top) { int end = -1, start = -1, blank = 0; for (int x = image.Width - 1; x >= 0; x--) { bool ink = false; for (int y = top + 5; y < top + 45 && !ink; y++) { var c = image.GetPixel(x, y); ink = c.R + c.G + c.B > 110; } if (ink) { if (end < 0) end = x; start = x; blank = 0; } else if (end >= 0 && ++blank >= 6) break; } return new[] { start, end }; } }'
"install $(App '--install' $Exe)"; Start-Sleep 8; if ((Foreground) -match 'StartMenuExperienceHost|SearchHost') { Key 0x1B; Start-Sleep 1 }; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 1; Click 1000 500
$info = New-Object Diagnostics.ProcessStartInfo 'pwsh'; $info.CreateNoWindow = $true; $info.UseShellExecute = $false; foreach ($part in '-NoProfile', '-File', "$Out\flash-windows.ps1", $wins) { $info.ArgumentList.Add($part) }; $maker = [Diagnostics.Process]::Start($info); Start-Sleep 3
Setting 'clock.position' 1; Setting 'native.seconds' 1; Setting 'clock.timesize' 18; Setting 'clock.datesize' 14; Setting 'native.combine' 0; Start-Sleep 4
function Burst($name) { $sheet = New-Object Drawing.Bitmap 1300, (22 * 50); $draw = [Drawing.Graphics]::FromImage($sheet); $watch = [Diagnostics.Stopwatch]::StartNew(); $times = @(); for ($i = 0; $i -lt 22; $i++) { $times += $watch.ElapsedMilliseconds; $draw.CopyFromScreen($(if ($env:JOIN) { 0 } else { 450 }), 1032, 0, ($i * 50), (New-Object Drawing.Size 1300, 48)); $spare = 90 * ($i + 1) - $watch.ElapsedMilliseconds; if ($spare -gt 0) { Start-Sleep -Milliseconds $spare } }; $draw.Dispose(); $sheet.Save("$(Resolve-Path $Out)\$name.png"); $spans = for ($i = 0; $i -lt 22; $i++) { $span = [Rows]::Last($sheet, $i * 50); $span[1] - $span[0] + 1 }; $rest = $spans[21]; $bad = @(for ($i = 0; $i -lt 22; $i++) { if ([math]::Abs($spans[$i] - $rest) -gt 6) { "$($times[$i]) ms: $($spans[$i])" } }); Check "clock stays clear, $name" ($rest -gt 60 -and $rest -lt 160 -and -not $bad) "clock $rest wide; $($bad -join ', ')" }
if ($env:JOIN) { Setting 'taskbar.align' 0; Setting 'monitor.enabled' 1; Setting 'layout.monitorjoin' 3; Setting 'layout.monitor' 1; Setting 'layout.clockturn' 1; Setting 'layout.clockjoin' 3; Setting 'layout.clock' 1; Start-Sleep 3; Write-Host "ROW $((Blocks).Raw)" }
foreach ($side in 'normal', 'slow') {
	if ($side -eq 'slow') { Setting 'motion.speed' 50; Start-Sleep 2 }
	[void](New-Item "$wins\w1"); Burst "$side-add-1"; Start-Sleep 2; [void](New-Item "$wins\w2"); Burst "$side-add-2"; Start-Sleep 2
	Remove-Item "$wins\w2"; Burst "$side-close-2"; Start-Sleep 1; Remove-Item "$wins\w1"; Burst "$side-close-1"; Start-Sleep 1
}
Stop-Process $maker -Force -EA SilentlyContinue; exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
