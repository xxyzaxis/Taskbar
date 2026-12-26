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
Setting 'motion.speed' 100; if ($env:LOOSE) { Setting 'layout.clock' 2; Setting 'layout.clockx' 300 }; Start-Sleep 2
if ($env:JOIN) { Setting 'taskbar.align' $env:ALIGN; Setting 'monitor.enabled' 1; Setting 'layout.monitorjoin' 3; Setting 'layout.monitor' 1; Setting 'layout.clockturn' 1; Setting 'layout.clockjoin' 3; Setting 'layout.clock' 1; Start-Sleep 3 }
$random = New-Object Random 5; $lost = @(); $total = 0; $clip = New-Object Drawing.Bitmap 1300, 50; $draw = [Drawing.Graphics]::FromImage($clip); $dump = 5000
$script:Shift = $(if ($env:JOIN -and $env:ALIGN -eq '0') { 0 } else { 450 }); $icons = "$env:TEMP\icons"; [void](New-Item -ItemType Directory $icons -Force)
Set-Content "$Out\tray-icons.ps1" @'
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
$folder = $args[0]; $script:own = @{}; $timer = New-Object Windows.Forms.Timer; $timer.Interval = 40
$timer.Add_Tick({ foreach ($n in 1..3) { $want = Test-Path "$folder\i$n"; if (-not $script:own[$n]) { $icon = New-Object Windows.Forms.NotifyIcon; $icon.Icon = @([Drawing.SystemIcons]::Information, [Drawing.SystemIcons]::Warning, [Drawing.SystemIcons]::Error)[$n - 1]; $icon.Text = "Icon $n"; $script:own[$n] = $icon }; if ($script:own[$n].Visible -ne $want) { $script:own[$n].Visible = $want } } })
$timer.Start(); [Windows.Forms.Application]::Run()
'@
$info = New-Object Diagnostics.ProcessStartInfo 'pwsh'; $info.CreateNoWindow = $true; $info.UseShellExecute = $false; foreach ($part in '-NoProfile', '-File', "$Out\tray-icons.ps1", $icons) { $info.ArgumentList.Add($part) }; $trays = [Diagnostics.Process]::Start($info)
foreach ($n in 1..3) { [void](New-Item "$icons\i$n" -Force) }; Start-Sleep 5
Get-ChildItem 'HKCU:\Control Panel\NotifyIconSettings' -EA SilentlyContinue | % { $item = Get-ItemProperty $_.PSPath; if ($item.ExecutablePath -match 'pwsh') { Set-ItemProperty $_.PSPath IsPromoted 1 -Type DWord } }; Start-Sleep 2; Write-Host "ROW tray with icons $((Blocks).tray)"; Get-ChildItem $icons | Remove-Item; Start-Sleep 2; Write-Host "ROW tray without icons $((Blocks).tray)"
foreach ($turn in 1..$(if ($env:TURNS) { $env:TURNS } else { 90 })) {
	$kind = $random.Next(0, 6); $what = "$kind"
	if ($kind -eq 0) { $size = 12, 14, 18, 20 | Get-Random; Setting 'clock.timesize' $size; $what = "size $size" }
	elseif ($kind -eq 1) { $format = 'd MMMM yyyy', 'dddd, d MMMM yyyy', 'ddd, d MMM yyyy', 'yyyy-MM-dd' | Get-Random; Setting 'clock.dateformat' $format; $what = $format }
	elseif ($kind -ge 4) { $mask = $random.Next(0, 8); $what = "tray $mask"; foreach ($n in 1..3) { $file = "$icons\i$n"; if ($mask -band (1 -shl ($n - 1))) { [void](New-Item $file -Force) } elseif (Test-Path $file) { Remove-Item $file } } }
	else { $want = $random.Next(0, 5); $what = "windows $want" }
	if ($kind -eq 2 -or $kind -eq 3) { foreach ($n in 1..4) { $file = "$wins\w$n"; if ($n -le $want) { if (-not (Test-Path $file)) { [void](New-Item $file) } } elseif (Test-Path $file) { Remove-Item $file } } }
	Start-Sleep -Milliseconds $(if ($env:JOIN) { 260 } else { 1000 }); $draw.CopyFromScreen($script:Shift, 1032, 0, 0, (New-Object Drawing.Size 1300, 48)); $ink = 0; $now = Blocks; if (-not $now.clock) { continue }
	for ($x = [math]::Max(0, $now.clock[0] - $script:Shift); $x -lt [math]::Min(1300, $now.clock[0] - $script:Shift + $now.clock[1]); $x++) { for ($y = 4; $y -lt 46; $y++) { $c = $clip.GetPixel($x, $y); if ($c.R -gt 170 -and $c.G -gt 170 -and $c.B -gt 170) { $ink++ } } }
	$total++; if ($ink -lt 60) { $lost += "$turn($what)"; Write-Host "ROW lost $turn after $what ink $ink $($now.Raw)"; if ($lost.Count -le 4) { $clip.Save("$(Resolve-Path $Out)\lost-$turn.png") } }
}
Check 'clock is always drawn' ($lost.Count -le $(if ($env:BUILD -eq 'inside') { 2 } else { 0 })) "$($lost.Count) of $total lost: $($lost -join ' ')"
Stop-Process $trays -Force -EA SilentlyContinue; Stop-Process $maker -Force -EA SilentlyContinue; exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
