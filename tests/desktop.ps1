. ./tests/Common.ps1
Add-Type -AssemblyName UIAutomationClient, UIAutomationTypes
function Places {
	$root = [Windows.Automation.AutomationElement]::RootElement; $by = [Windows.Automation.AutomationElement]
	$list = $null
	foreach ($name in 'Progman', 'WorkerW') { foreach ($top in $root.FindAll('Children', (New-Object Windows.Automation.PropertyCondition ($by::ClassNameProperty), $name))) { $found = $top.FindFirst('Descendants', (New-Object Windows.Automation.PropertyCondition ($by::ClassNameProperty), 'SysListView32')); if ($found) { $list = $found } } }
	$map = @{}; if ($list) { foreach ($item in $list.FindAll('Children', [Windows.Automation.Condition]::TrueCondition)) { $area = $item.Current.BoundingRectangle; if ($item.Current.Name) { $map[$item.Current.Name] = @([int]$area.X, [int]$area.Y, [int]$area.Width, [int]$area.Height) } } }
	$map
}
function Differ($a, $b) { $n = 0; for ($x = 100; $x -lt 1820; $x += 12) { for ($y = 60; $y -lt 1000; $y += 12) { if ([math]::Abs($a.GetPixel($x, $y).G - $b.GetPixel($x, $y).G) -gt 20) { $n++ } } }; $n }
function Moved($a, $b) { $far = 0; foreach ($key in $a.Keys) { if (-not $b[$key] -or [math]::Abs($a[$key][0] - $b[$key][0]) -gt 2 -or [math]::Abs($a[$key][1] - $b[$key][1]) -gt 2) { $far++; Write-Host "moved $key from $($a[$key]) to $($b[$key])" } }; $far }
function Overlaps($map) { $list = @($map.Values); $n = 0; for ($i = 0; $i -lt $list.Count; $i++) { for ($j = $i + 1; $j -lt $list.Count; $j++) { if ([math]::Abs($list[$i][0] + $list[$i][2] / 2 - $list[$j][0] - $list[$j][2] / 2) -lt 60 -and [math]::Abs($list[$i][1] - $list[$j][1]) -lt 60) { $n++ } } }; $n }
function Scene { Get-CimInstance Win32_Process -Filter "Name='TaskbarStart.exe'" | ? CommandLine -match '--desktop ' }
function Spare { (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep -Milliseconds 700; Click 1000 14; Start-Sleep -Milliseconds 200; Move-To 1900 14 }
$desk = [Environment]::GetFolderPath('Desktop'); $maker = New-Object -ComObject WScript.Shell
$programs = 'notepad', 'charmap', 'calc', 'mspaint', 'regedit', 'taskmgr', 'perfmon', 'cmd', 'write', 'control', 'eventvwr', 'msinfo32', 'cleanmgr', 'resmon'
foreach ($name in $programs) { $path = "$env:SystemRoot\System32\$name.exe"; if (-not (Test-Path $path)) { $path = "$env:SystemRoot\$name.exe" }; if (Test-Path $path) { $link = $maker.CreateShortcut("$desk\Test $name.lnk"); $link.TargetPath = $path; $link.Save() } }
Prepare-Desktop
"install $(App '--install --startup' $Exe)"; Start-Sleep 7; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 2; Spare; Start-Sleep 1
$first = Places; "icons $($first.Count)"; [void](Shot 'before')
Key 0x5B; Start-Sleep 2; $wide = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'; $left, $top, $gear = if ($wide) { 543, 154, @(1260, 987) } else { 639, 294, @(1162, 985) }
Click $gear[0] $gear[1]; Start-Sleep 1; Click ($left + 70) ($top + 95 + 185); Start-Sleep 1; $one = Shot 'gallery'; Start-Sleep -Milliseconds 600; $two = Shot 'gallery-2'; Check 'previews move' ((Differ $one $two) -gt 8) (Differ $one $two)
$pick = Find-Element 'Saturn' 'NameProperty'; if ($pick) { $pick.GetCurrentPattern([Windows.Automation.InvokePattern]::Pattern).Invoke() }; Start-Sleep 5; [void](Shot 'chosen'); Key 0x1B; Start-Sleep 1
Check 'scene starts from settings' (@(Scene).Count -eq 1); Spare; Start-Sleep 5
Add-Type @'
using System; using System.Text; using System.Runtime.InteropServices;
public static class Look { [StructLayout(LayoutKind.Sequential)] public struct R { public int l, t, r, b; }
[DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr w); [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow(); [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr w, out R r); [DllImport("user32.dll")] static extern IntPtr GetWindow(IntPtr w, uint k); [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr w, StringBuilder s, int n); [DllImport("dwmapi.dll")] static extern int DwmGetWindowAttribute(IntPtr w, int a, out int v, int n);
static string C(IntPtr w) { var s = new StringBuilder(64); GetClassNameW(w, s, 64); return s.ToString(); }
public static string Front() { var w = GetForegroundWindow(); R r; GetWindowRect(w, out r); int c; DwmGetWindowAttribute(w, 14, out c, 4); return C(w) + " visible " + IsWindowVisible(w) + " cloaked " + c + " rect " + r.l + "," + r.t + "," + r.r + "," + r.b + " owner " + C(GetWindow(w, 4)); } }
'@
[void](Shot 'spin'); Click 300 850 -Right; foreach ($t in 1..5) { Start-Sleep -Milliseconds 300; "D spin $t $([Look]::Front())" }; [void](Shot 'menu-spin'); Key 0x1B; Start-Sleep 1; "D closed $([Look]::Front())"
Click 300 850; Start-Sleep -Milliseconds 700; Move-To 1000 560; Start-Sleep -Milliseconds 200; Move-To 1010 560; Start-Sleep 1; Click 300 850 -Right; foreach ($t in 1..5) { Start-Sleep -Milliseconds 300; "D rest $t $([Look]::Front())" }; [void](Shot 'menu-rest'); Key 0x1B; Start-Sleep 1; "D closed $([Look]::Front())"
exit 0
