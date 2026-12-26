. ./tests/Common.ps1
Add-Type -ReferencedAssemblies System.Drawing.Common,System.Drawing.Primitives,System.Runtime,System.Private.Windows.GdiPlus,System.Private.Windows.Core @'
using System; using System.Drawing; using System.Drawing.Imaging; using System.Runtime.InteropServices;
public static class Pixels {
	static int[] Read(Bitmap image, Rectangle area) {
		var data = image.LockBits(area, ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
		var values = new int[area.Width * area.Height];
		for (int row = 0; row < area.Height; row++) Marshal.Copy(data.Scan0 + row * data.Stride, values, row * area.Width, area.Width);
		image.UnlockBits(data); return values; }
	public static double Same(Bitmap first, Bitmap second, int x, int y, int width, int height) {
		var area = new Rectangle(x, y, width, height); var a = Read(first, area); var b = Read(second, area); int same = 0;
		for (int index = 0; index < a.Length; index++) if ((a[index] & 0xFFFFFF) == (b[index] & 0xFFFFFF)) same++;
		return (double)same / a.Length; }
	public static double Black(Bitmap image, int x, int y, int width, int height) {
		var a = Read(image, new Rectangle(x, y, width, height)); int same = 0;
		foreach (var value in a) if ((value & 0xFFFFFF) == 0) same++;
		return (double)same / a.Length; } }
'@
$wide = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'
$left, $top, $width, $height = if ($wide) { 543, 154, 834, 866 } else { 639, 294, 642, 726 }
$gear = if ($wide) { 1260, 987 } else { 1162, 985 }
$run = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$mode = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize'
$empty = 1400, 1034, 160, 45
function Modules($name) { @(Get-Process $name -EA SilentlyContinue | % { $_.Modules } | ? ModuleName -like 'style-*') }
function Is-Transparent($tag) { $image = Shot $tag; $score = [Pixels]::Same($image, $script:Wallpaper, $empty[0], $empty[1], $empty[2], $empty[3]); Check "taskbar transparent: $tag" ($score -gt .999) $score }
function Open-Start { Key 0x1B; Start-Sleep -Milliseconds 500; Key 0x5B; Start-Sleep 2 }

Prepare-Desktop
[void](Shot 'native-taskbar')
$nativeMode = (Get-ItemProperty $mode).SystemUsesLightTheme
$nativeLoad = (Get-Process explorer | Measure-Object PrivateMemorySize64 -Sum).Sum / 1MB

Check 'silent install' ((App '--install' $Exe) -eq 0)
Start-Sleep 5; Key 0x1B; Click 1000 500; Start-Sleep 6
Check 'no window on start' (-not (Get-Process TaskbarStart, WindowsTerminal, OpenConsole -EA SilentlyContinue | ? MainWindowTitle -match 'TaskbarStart'))
Check 'loaded in explorer' (Modules explorer)
Check 'loaded in Start' (Modules StartMenuExperienceHost)
Check 'startup entry' ((Get-ItemProperty $run).TaskbarStart -like '*TaskbarStart.exe" --background') (Get-ItemProperty $run).TaskbarStart
Setting 'general.startup' 0; Start-Sleep 1; Check 'startup can be turned off' (-not (Get-ItemProperty $run).TaskbarStart); [void](App '--install --keep' $Exe); Start-Sleep 4; Check 'startup stays off after an update' (-not (Get-ItemProperty $run).TaskbarStart)
Setting 'general.startupknown' 0; [void](App '--install --keep' $Exe); Start-Sleep 5; Check 'older installs get startup once' ((Get-ItemProperty $run).TaskbarStart); Setting 'general.startup' 1; Start-Sleep 1

Setting 'taskbar.autohide' 1; Click 1000 500; Start-Sleep 4
$script:Wallpaper = Shot 'wallpaper'
Setting 'taskbar.autohide' 0; Start-Sleep 3
Is-Transparent 'styled-taskbar'
Setting 'taskbar.autohide' -1; Start-Sleep 1

Open-Start; $image = Shot 'styled-start'
Check 'Start background is #000000' ([Pixels]::Black($image, $left + 4, $top + 60, 24, $height - 120) -eq 1)
Check 'Start edges are #000000' (([Pixels]::Black($image, $left + 20, $top, $width - 40, 1) + [Pixels]::Black($image, $left, $top + 20, 1, $height - 40) + [Pixels]::Black($image, $left + $width - 1, $top + 20, 1, $height - 40)) -eq 3)
Check 'Start footer has no divider' ([Pixels]::Black($image, $left + 60, $top + $height - 62, 300, 3) -eq 1)

Click $gear[0] $gear[1]; Start-Sleep 1; $before = Shot 'styled-panel'
Open-Page 1; Start-Sleep 1; [void](Shot 'styled-panel-taskbar')
Click ($left + $width - 60) ($top + 134); Start-Sleep 1
Check 'panel toggle saves' ((Get-Content $Ini) -contains 'taskbar.transparent=0')
Click ($left + $width - 60) ($top + 134); Start-Sleep 1
Check 'panel toggle saves back' ((Get-Content $Ini) -contains 'taskbar.transparent=1')
Open-Page 3; Start-Sleep 1; [void](Shot 'styled-panel-clock')
Click ($left + 42) ($top + 38); Start-Sleep 1; $image = Shot 'styled-panel-closed'
Check 'panel closes to Start' ([Pixels]::Same($image, $before, $left, $top, $width, $height) -lt .99)
Key 0x1B; Start-Sleep 1

Open-Start; Key 0x4E; Start-Sleep -Milliseconds 200; Key 0x4F; Start-Sleep 4; $image = Shot 'styled-search'; if ($image.GetPixel($left + 200, 700).R -gt 240) { Start-Sleep 2; $image = Shot 'styled-search' }; Key 0x1B; Key 0x1B; Start-Sleep 1
Check 'search edges are #000000' ([Pixels]::Black($image, $(if ($wide) { 546 } else { 578 }), 400, 4, 400) -eq 1)

Get-Process StartMenuExperienceHost | Stop-Process -Force; Start-Sleep 5
Open-Start; $image = Shot 'start-restarted'
Check 'recovers from Start restart' ([Pixels]::Black($image, $left + 4, $top + 60, 24, 500) -eq 1)
Key 0x1B

foreach ($round in 1..2) {
	Get-Process explorer | Stop-Process -Force; Start-Sleep 10; Key 0x1B; Start-Sleep 1
	Is-Transparent "explorer-restart-$round"
}
Check 'single instance per process' ((Modules explorer).Count -eq 1) (Modules explorer).Count

Setting 'clock.dateformat' 'yyyy-MM-dd'
Get-Process TaskbarStart | Stop-Process -Force; Start-Sleep 1
Invoke-CimMethod Win32_Process -MethodName Create -Arguments @{ CommandLine = (Get-ItemProperty $run).TaskbarStart } | Out-Null; Start-Sleep 3
Check 'no window after sign-in launch' (-not (Get-Process TaskbarStart, WindowsTerminal, OpenConsole -EA SilentlyContinue | ? MainWindowTitle -match 'TaskbarStart'))
Check 'settings persist after relaunch' ((Get-Content $Ini) -contains 'clock.dateformat=yyyy-MM-dd')
Setting 'clock.dateformat' 'd MMMM yyyy'

[void][Native]::SystemParametersInfo(0x9F, 2, [IntPtr]::Zero, 1); Start-Sleep 5; [void](Shot 'scale-150'); Open-Start; [void](Shot 'scale-150-start'); Key 0x1B
[void][Native]::SystemParametersInfo(0x9F, 0, [IntPtr]::Zero, 1); Start-Sleep 5
Is-Transparent 'after-scale'

$beforeStart = (Get-Process StartMenuExperienceHost).PrivateMemorySize64 / 1MB; $startId = (Get-Process StartMenuExperienceHost).Id
foreach ($round in 1..40) { Key 0x5B; Start-Sleep -Milliseconds 350 }
Start-Sleep 2; $process = Get-Process StartMenuExperienceHost
Check 'survives 20 open and close cycles' ($process.Id -eq $startId) ('{0:n0} to {1:n0} MB' -f $beforeStart, ($process.PrivateMemorySize64 / 1MB))
Key 0x1B; Click 1000 500; Start-Sleep 5

$host1 = Get-Process TaskbarStart; $cpu = $host1.TotalProcessorTime.TotalMilliseconds; $shell = (Get-Process explorer | Measure-Object { $_.TotalProcessorTime.TotalMilliseconds } -Sum).Sum
Start-Sleep 20; $host1.Refresh()
Check 'idle CPU' (($host1.TotalProcessorTime.TotalMilliseconds - $cpu) -le 16) ('{0} ms in 20 s' -f ($host1.TotalProcessorTime.TotalMilliseconds - $cpu))
Check 'memory' ($host1.PrivateMemorySize64 -lt 8MB) ('private {0:n1} MB, working set {1:n1} MB' -f ($host1.PrivateMemorySize64 / 1MB), ($host1.WorkingSet64 / 1MB))
Write-Host ('explorer private MB native {0:n0}, now {1:n0}; explorer CPU {2} ms in 20 s' -f $nativeLoad, ((Get-Process explorer | Measure-Object PrivateMemorySize64 -Sum).Sum / 1MB), ((Get-Process explorer | Measure-Object { $_.TotalProcessorTime.TotalMilliseconds } -Sum).Sum - $shell))

Key 0x11, 0x12, 0x10, 0x55; Start-Sleep 4; [void](Shot 'killswitch-off')
Check 'hotkey turns off' ((Get-Content $Ini) -contains 'general.enabled=0')
Check 'theme restored' ((Get-ItemProperty $mode).SystemUsesLightTheme -eq $nativeMode)
Open-Start; [void](Shot 'killswitch-off-start'); Key 0x1B; Start-Sleep 1
Check 'Start is native when off' (-not (Modules StartMenuExperienceHost))
Key 0x11, 0x12, 0x10, 0x55; Start-Sleep 7; Is-Transparent 'killswitch-on'
Check 'command turns off' ((App '--off') -eq 0); Start-Sleep 3
Check 'command turns on' ((App '--on') -eq 0); Start-Sleep 5; Is-Transparent 'command-on'

$faults = @(Own-Crashes)
Check 'no crashes logged' ($faults.Count -eq 0) $faults

foreach ($round in 1..3) {
	$process = Get-Process StartMenuExperienceHost -EA SilentlyContinue
	if ($process) { Key 0x1B; [void][Native]::TerminateProcess([Native]::OpenProcess(1, $false, $process.Id), 3221225477) }
	Start-Sleep 2; Key 0x5B; Start-Sleep 5; Key 0x1B
}
Check 'safe mode after three crashes' ((Get-Content $Ini) -contains 'general.enabled=0')
[void](App '--on'); Start-Sleep 6; Is-Transparent 'after-safe-mode'

Copy-Item "$Data\*" $Out
Get-Content "$Data\*.log" | Set-Content "$Out\all.log"
Check 'uninstall' ((App '--uninstall --silent') -eq 0); Start-Sleep 12; [void](Shot 'uninstalled'); Check 'no stray window' (-not ((New-Object -ComObject Shell.Application).Windows() | % { $_ }))
Check 'files removed' (-not (Test-Path $Base)) (Get-ChildItem $Base -Recurse -EA SilentlyContinue | % Name)
Check 'startup entry removed' (-not (Get-ItemProperty $run).TaskbarStart)
Check 'uninstall entry removed' (-not (Test-Path 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\TaskbarStart'))
Check 'theme restored after uninstall' ((Get-ItemProperty $mode).SystemUsesLightTheme -eq $nativeMode)
Check 'explorer runs clean' ((Get-Process explorer -EA SilentlyContinue) -and -not (Modules explorer))
$late = Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error' } -EA SilentlyContinue | ? Message -match 'explorer|StartMenu|SearchHost|TaskbarStart'
Write-Host "crashes after forced kills: $(@($late).Count)" ($late | % { ($_.Message -split "`n")[0..3] -join ' ' })
$script:Results | ConvertTo-Json | Set-Content "$Out\results.json"
Write-Host "$(@($script:Results | ? Pass).Count) of $($script:Results.Count) passed"
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
