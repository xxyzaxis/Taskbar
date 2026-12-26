Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type -ReferencedAssemblies System.Drawing.Common,System.Drawing.Primitives,System.Windows.Forms,System.Runtime,System.Console @'
using System;
using System.Runtime.InteropServices;
public static class Native {
	[DllImport("user32.dll")] public static extern void keybd_event(byte key, byte scan, uint flags, UIntPtr extra);
	[DllImport("user32.dll")] public static extern void mouse_event(uint flags, int x, int y, int data, UIntPtr extra);
	[DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
	[DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
	[DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr window, out uint id);
	[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindow(string type, string name);
	[StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
	[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr window, out RECT area);
	[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
	[DllImport("user32.dll")] public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr context);
	[DllImport("kernel32.dll")] public static extern IntPtr OpenProcess(uint access, bool inherit, int id);
	[DllImport("kernel32.dll")] public static extern bool TerminateProcess(IntPtr process, uint code);
	[DllImport("user32.dll")] public static extern bool SystemParametersInfo(uint action, int value, IntPtr data, uint flags);
	[StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)] public struct DEVMODE {
		[MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Device;
		public short SpecVersion, DriverVersion, Size, DriverExtra; public int Fields, X, Y, Orientation, FixedOutput;
		public short Color, Duplex, YResolution, TTOption, Collate;
		[MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Form;
		public short LogPixels; public int Bits, Width, Height, Flags, Frequency, a, b, c, d, e, f, g, h; }
	[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern bool EnumDisplaySettings(string name, int mode, ref DEVMODE data);
	[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int ChangeDisplaySettings(ref DEVMODE data, int flags);
	public static int Resize(int width, int height) {
		var data = new DEVMODE(); data.Size = (short)Marshal.SizeOf(data);
		EnumDisplaySettings(null, -1, ref data); data.Width = width; data.Height = height; data.Fields = 0x180000;
		return ChangeDisplaySettings(ref data, 0); }
}
'@
[void][Native]::SetProcessDPIAware()
$Out = Join-Path $PWD 'out'
New-Item -ItemType Directory -Force $Out | Out-Null
$Base = "$env:LOCALAPPDATA\Programs\TaskbarStart"
$Data = "$Base\data"
$Ini = "$Data\settings.ini"
$script:Results = @()

function Check($name, $ok, $detail = '') {
	$script:Results += [pscustomobject]@{ Test = $name; Pass = [bool]$ok; Detail = "$detail" }
	Write-Host ("{0} {1} {2}" -f $(if ($ok) { 'PASS' } else { 'FAIL' }), $name, $detail)
}
function Shot($name) {
	[void][Native]::SetThreadDpiAwarenessContext([IntPtr](-4))
	$area = New-Object Drawing.Rectangle 0, 0, $(if ($script:IsPrepared) { 1920 } else { 1024 }), $(if ($script:IsPrepared) { 1080 } else { 768 })
	$image = New-Object Drawing.Bitmap $area.Width, $area.Height
	$graphics = [Drawing.Graphics]::FromImage($image)
	$graphics.CopyFromScreen($area.Location, [Drawing.Point]::Empty, $area.Size)
	$graphics.Dispose()
	if ($name) { $image.Save("$Out\$name.png") }
	$image
}
function Key([byte[]]$keys) {
	foreach ($key in $keys) { [Native]::keybd_event($key, 0, 0, [UIntPtr]::Zero) }
	[array]::Reverse($keys)
	foreach ($key in $keys) { [Native]::keybd_event($key, 0, 2, [UIntPtr]::Zero) }
}
function Move-To($x, $y) { [void][Native]::SetCursorPos($x, $y); [Native]::mouse_event(1, 1, 0, 0, [UIntPtr]::Zero) }
function Click($x, $y, [switch]$Right) {
	Move-To $x $y; Start-Sleep -Milliseconds 120
	$down, $up = if ($Right) { 8, 16 } else { 2, 4 }
	[Native]::mouse_event($down, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 60; [Native]::mouse_event($up, 0, 0, 0, [UIntPtr]::Zero)
}
function Setting($key, $value) {
	$text = Get-Content $Ini -Raw -Encoding utf8
	$text = $text -replace "(?m)^$([regex]::Escape($key))=.*?\r?$", "$key=$value"
	[IO.File]::WriteAllText($Ini, $text)
	Start-Sleep -Milliseconds 700
}
function Foreground { $id = 0; [void][Native]::GetWindowThreadProcessId([Native]::GetForegroundWindow(), [ref]$id); (Get-Process -Id $id -EA SilentlyContinue).Name }
function Prepare-Desktop {
	New-Item 'HKLM:\SOFTWARE\Policies\Microsoft\Windows\OOBE' -Force | Out-Null
	Set-ItemProperty 'HKLM:\SOFTWARE\Policies\Microsoft\Windows\OOBE' DisablePrivacyExperience 1 -Type DWord
	foreach ($attempt in 1..5) {
		Get-Process WWAHost, UserOOBEBroker, CloudExperienceHostBroker, SystemSettings -EA SilentlyContinue | Stop-Process -Force -EA SilentlyContinue
		Start-Sleep 1
	}
	"resize $([Native]::Resize(1920, 1080))"
	$script:IsPrepared = $true
	Get-Process WindowsTerminal, wsl -EA SilentlyContinue | ? { $_.MainWindowTitle -match 'wsl' } | Stop-Process -Force -EA SilentlyContinue
	Start-Sleep 3
	Get-Process rundll32, SystemPropertiesAdvanced, SystemPropertiesPerformance, sysdm.cpl, wsl -EA SilentlyContinue | Stop-Process -Force -EA SilentlyContinue
	(New-Object -ComObject Shell.Application).MinimizeAll()
	Start-Sleep 2
}
function App([string]$arguments, $exe = "$Base\TaskbarStart.exe") {
	$process = Start-Process $exe $arguments -PassThru
	$null = $process.Handle
	if (-not $process.WaitForExit(60000)) { $process.Kill(); return -1 }
	$process.ExitCode
}
$Exe = "$PWD\dist\$(if ($env:BUILD) { "$env:BUILD\" })Setup-$(if ($env:PROCESSOR_ARCHITECTURE -eq 'ARM64') { 'arm64' } else { 'x64' }).exe"
Add-Type -AssemblyName UIAutomationClient, UIAutomationTypes
function Find-Element($id, $property = 'AutomationIdProperty', $wait = 4) {
	$until = (Get-Date).AddSeconds($wait)
	$condition = New-Object Windows.Automation.PropertyCondition ([Windows.Automation.AutomationElement]::$property), $id
	do {
		foreach ($pair in @('Windows.UI.Core.CoreWindow', 'Start'), @('Windows.UI.Core.CoreWindow', 'Search'), @('Shell_TrayWnd', $null)) {
			$handle = [Native]::FindWindow($pair[0], $pair[1])
			if ($handle -eq [IntPtr]::Zero) { continue }
			$found = [Windows.Automation.AutomationElement]::FromHandle($handle).FindFirst('Descendants', $condition)
			if ($found) { return $found }
		}
		Start-Sleep -Milliseconds 200
	} while ((Get-Date) -lt $until)
}
function Click-Element($id, $property = 'AutomationIdProperty') {
	$element = Find-Element $id $property
	if (-not $element) { Write-Host "missing $id"; return $false }
	$area = $element.Current.BoundingRectangle
	Click ([int]($area.X + $area.Width / 2)) ([int]($area.Y + $area.Height / 2))
	Start-Sleep -Milliseconds 900
	$true
}
function Own-Crashes {
	$events = @(Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error' } -EA SilentlyContinue | ? Message -match 'explorer|StartMenu|SearchHost|TaskbarStart')
	if (-not $events) { return }
	$log = Get-Content "$Data\host.log" -EA SilentlyContinue
	foreach ($event in $events) {
		$text = $event.Message -replace '\s+', ' '
		$id = if ($text -match 'process id: 0x([0-9A-Fa-f]+)') { [Convert]::ToInt32($Matches[1], 16) }
		$isForeign = $id -and $log -and -not ($log -match "inject $id status 0 ") -and ($log -match "inject $id status -")
		Write-Host "CRASH process $id, module was loaded: $(-not $isForeign) $text"
		if (-not $isForeign) { $text }
	}
}
function Open-Page($id) {
	foreach ($try in 1..5) { $entry = Find-Element "StylePage$id"; $press = $null; if ($entry -and $entry.TryGetCurrentPattern([Windows.Automation.InvokePattern]::Pattern, [ref]$press)) { $press.Invoke(); Start-Sleep -Milliseconds 700; return }; Start-Sleep -Milliseconds 500 }
	Write-Host "missing page $id"
}
$script:Turn = 100
function Blocks {
	$script:Turn++; Setting 'general.dump' $script:Turn; Start-Sleep -Milliseconds 300
	$line = (Get-Content "$Data\shell-0.log" | Select-String 'blocks edit' | Select-Object -Last 1).Line; $found = @{ Raw = $line }
	foreach ($hit in [regex]::Matches($line, '(start|search|taskview|widgets|apps|clock|tray|media|monitor|edit|bar) (-?\d+)(?: (-?\d+))?')) { $found[$hit.Groups[1].Value] = @([int]$hit.Groups[2].Value, [int]('0' + $hit.Groups[3].Value)) }
	$found
}
function Middle($part) { $part[0] + $part[1] / 2 }
function Clashes($now) {
	$bars = @(foreach ($name in 'start', 'search', 'taskview', 'widgets', 'apps', 'clock', 'tray', 'media', 'monitor') { if ($now[$name] -and $now[$name][1] -gt 0) { ,@($name, $now[$name][0], ($now[$name][0] + $now[$name][1])) } }) | Sort-Object { $_[1] }
	$found = @(); for ($i = 1; $i -lt $bars.Count; $i++) { if ($bars[$i][1] -lt $bars[$i - 1][2] - 1) { $found += "$($bars[$i - 1][0]) and $($bars[$i][0])" } }
	foreach ($bar in $bars) { if ($bar[1] -lt -1 -or $bar[2] -gt 1921) { $found += "$($bar[0]) off screen" } }; $found -join ', '
}
