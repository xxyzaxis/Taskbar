. ./tests/Common.ps1
Add-Type @'
using System; using System.Collections.Concurrent; using System.Runtime.InteropServices; using System.Threading;
public static class Keys {
	delegate IntPtr Hook(int code, IntPtr w, IntPtr l); static Hook hook; public static ConcurrentQueue<int> Seen = new ConcurrentQueue<int>();
	[DllImport("user32.dll")] static extern IntPtr SetWindowsHookEx(int id, Hook h, IntPtr m, uint t); [DllImport("user32.dll")] static extern IntPtr CallNextHookEx(IntPtr h, int c, IntPtr w, IntPtr l);
	[DllImport("user32.dll")] static extern int GetMessage(out MSG m, IntPtr w, uint a, uint b); [StructLayout(LayoutKind.Sequential)] struct MSG { public IntPtr w; public uint m; public IntPtr a, b; public uint t; public int x, y; }
	[DllImport("kernel32.dll", CharSet = CharSet.Unicode)] static extern IntPtr GetModuleHandle(string n);
	public static bool Block = true;
	public static void Start() { var thread = new Thread(() => { hook = (c, w, l) => { if (c >= 0) { if ((int)w == 0x100 || (int)w == 0x104) Seen.Enqueue(Marshal.ReadInt32(l)); if (Block) return (IntPtr)1; } return CallNextHookEx(IntPtr.Zero, c, w, l); }; SetWindowsHookEx(13, hook, GetModuleHandle(null), 0); MSG m; while (GetMessage(out m, IntPtr.Zero, 0, 0) > 0) { } }); thread.IsBackground = true; thread.Start(); }
	public static string Take() { var list = Seen.ToArray(); int ignored; while (Seen.TryDequeue(out ignored)) { } return string.Join(",", list); } }
'@
function Wheel($x, $notches) { Move-To $x 1056; Start-Sleep -Milliseconds 300; foreach ($i in 1..[math]::Abs($notches)) { [Native]::mouse_event(0x800, 0, 0, 120 * [math]::Sign($notches), [UIntPtr]::Zero); Start-Sleep -Milliseconds 120 }; Start-Sleep -Milliseconds 400; [Keys]::Take() }
function Same($name, $got, $wanted) { Check $name ($got -eq $wanted) "sent $got, expected $wanted" }
Prepare-Desktop
"install $(App '--install --startup' $Exe)"; Start-Sleep 8; Click 1000 500; Start-Sleep 3
[void](Shot 'before'); [Keys]::Start(); Start-Sleep 1; [void][Keys]::Take()
$empty = 1480; $tray = 1830; $icon = if ($env:PROCESSOR_ARCHITECTURE -eq 'ARM64') { 1072 } else { 1072 }
Same 'scroll does nothing by default' (Wheel $empty 2) ''
Setting 'scroll.empty' 1; Same 'scroll up raises volume' (Wheel $empty 2) '175,175'; Same 'scroll down lowers volume' (Wheel $empty -2) '174,174'
Setting 'scroll.volumestep' 6; Same 'volume step' (Wheel $empty 1) '175,175,175'; Setting 'scroll.volumestep' 2
Same 'icons are separate' (Wheel $icon 1) ''
Setting 'scroll.icons' 3; Same 'scroll over icons switches windows' (Wheel $icon -1) '164,27'
Setting 'scroll.tray' 2; Same 'scroll over tray switches desktops' (Wheel $tray -1) '91,162,39'
Setting 'click.double' 2; Click $empty 1056; Start-Sleep -Milliseconds 60; Click $empty 1056; Start-Sleep 1; Same 'double-click opens Task Manager' ([Keys]::Take()) '162,160,27'
Setting 'click.middle' 1; Move-To $empty 1056; Start-Sleep -Milliseconds 700; [Native]::mouse_event(32, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 60; [Native]::mouse_event(64, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep 1; Same 'middle-click shows desktop' ([Keys]::Take()) '91,68'
[Keys]::Block = $false
Setting 'taskbar.iconsize' 30; Start-Sleep 1; [void](Shot 'icons30'); Setting 'taskbar.iconsize' 18; Start-Sleep 1; [void](Shot 'icons18'); Setting 'taskbar.iconsize' 0; Move-To 1000 500; Start-Sleep 2; $plain = Shot 'dock-before'
Setting 'dock.enabled' 1; foreach ($x in 1000..1072) { if ($x % 4 -eq 0) { Move-To $x 1056; Start-Sleep -Milliseconds 15 } }; Start-Sleep 1; $grown = Shot 'dock'; Move-To 1000 500; Start-Sleep 1; $left = Shot 'dock-left'; function Changed($a, $b) { $n = 0; foreach ($x in 0..44) { foreach ($y in 0..9) { if ([math]::Abs($a.GetPixel(960 + $x * 4, 1034 + $y * 4).G - $b.GetPixel(960 + $x * 4, 1034 + $y * 4).G) -gt 25) { $n++ } } }; $n }; Check 'dock effect grows icons' ((Changed $plain $grown) -gt 25) (Changed $plain $grown); Check 'dock effect resets' ((Changed $plain $left) -lt 6) (Changed $plain $left); Setting 'dock.enabled' 0
Setting 'tray.chevron' 0; Setting 'tray.bell' 0; Setting 'native.seconds' 1; Setting 'native.combine' 2; Setting 'native.endtask' 1; Start-Sleep 5; [void](Shot 'native')
$advanced = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\Advanced'
Check 'seconds set' ((Get-ItemProperty $advanced).ShowSecondsInSystemClock -eq 1); Check 'end task set' ((Get-ItemProperty "$advanced\TaskbarDeveloperSettings").TaskbarEndTask -eq 1)
[void](App '--off'); Start-Sleep 5; [void](Shot 'off')
Check 'seconds restored' (-not (Get-ItemProperty $advanced).ShowSecondsInSystemClock); Check 'end task restored' (-not (Get-ItemProperty "$advanced\TaskbarDeveloperSettings" -EA SilentlyContinue).TaskbarEndTask)
[void](Wheel $empty 1); Same 'off means off' (Wheel $empty 1) ''
[void](App '--on'); Start-Sleep 6; Key 0x5B; Start-Sleep 2; $wide = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'; $left, $top, $gear = if ($wide) { 543, 154, @(1260, 987) } else { 639, 294, @(1162, 985) }
Click $gear[0] $gear[1]; Start-Sleep 1; Click ($left + 70) ($top + 95 + 222); Start-Sleep 1; [void](Shot 'page')
Set-Clipboard 'empty'; Click ($left + 70) ($top + 95 + 296); Start-Sleep 1; $copy = Find-Element 'Copy taskbar report' 'NameProperty'
if ($copy) { $copy.GetCurrentPattern([Windows.Automation.InvokePattern]::Pattern).Invoke(); Start-Sleep 1 }
[void](Shot 'report'); $report = (Get-Clipboard) -join ' | '; Check 'report copies' ($report -match 'Windows \d+H\d.*row.*tray|Windows \d+H\d.*tray.*row') $report.Substring(0, [math]::Min(160, $report.Length)); Key 0x1B
Get-Content "$Data\shell-*.log" | Select-String 'failed'
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
