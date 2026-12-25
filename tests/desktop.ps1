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
Add-Type -Name Cover -Namespace Seen -MemberDefinition '[DllImport("user32.dll")] public static extern bool IsIconic(IntPtr window); [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr window);'
function Is-Covered { [bool](Get-Process WindowsTerminal -EA SilentlyContinue | ? { $_.MainWindowHandle -ne 0 -and [Seen.Cover]::IsWindowVisible($_.MainWindowHandle) -and -not [Seen.Cover]::IsIconic($_.MainWindowHandle) }) }
function Spins($name) { foreach ($try in 1..5) { $one = Shot $name; Start-Sleep -Milliseconds 800; $two = Shot ''; $n = Differ $one $two; if ($n -gt 60 -or ((Foreground) -eq 'explorer' -and -not (Is-Covered))) { break }; Write-Host "$name retried, $(Foreground) had focus"; Spare; Start-Sleep 5 }; $n }
$desk = [Environment]::GetFolderPath('Desktop'); $maker = New-Object -ComObject WScript.Shell
$programs = 'notepad', 'charmap', 'calc', 'mspaint', 'regedit', 'taskmgr', 'perfmon', 'cmd', 'write', 'control', 'eventvwr', 'msinfo32', 'cleanmgr', 'resmon'
foreach ($name in $programs) { $path = "$env:SystemRoot\System32\$name.exe"; if (-not (Test-Path $path)) { $path = "$env:SystemRoot\$name.exe" }; if (Test-Path $path) { $link = $maker.CreateShortcut("$desk\Test $name.lnk"); $link.TargetPath = $path; $link.Save() } }
Prepare-Desktop
"install $(App '--install --startup' $Exe)"; Start-Sleep 7; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 2; Spare; Start-Sleep 1
$first = Places; "icons $($first.Count)"; [void](Shot 'before')
Key 0x5B; Start-Sleep 2; $wide = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'; $left, $top, $gear = if ($wide) { 543, 154, @(1260, 987) } else { 639, 294, @(1162, 985) }
Click $gear[0] $gear[1]; Start-Sleep 1; Click ($left + 70) ($top + 95 + 185); Start-Sleep 1; $one = Shot 'gallery'; Start-Sleep -Milliseconds 600; $two = Shot 'gallery-2'; Check 'previews move' ((Differ $one $two) -gt 8) (Differ $one $two)
$pick = Find-Element 'Saturn' 'NameProperty'; if ($pick) { $pick.GetCurrentPattern([Windows.Automation.InvokePattern]::Pattern).Invoke() }; Start-Sleep 5; [void](Shot 'chosen'); Key 0x1B; Start-Sleep 6; $n = Spins 'closed-start'; Check 'moves right after closing Start' ($n -gt 60) "$n $(Setting 'general.dump' 400; Get-Content "$Data\desktop-state.txt" -TotalCount 1) $(Foreground)"
Check 'scene starts from settings' (@(Scene).Count -eq 1); Spare; Start-Sleep 5
$n = Spins 'saturn'; Check 'icons spin' ($n -gt 60) $n
$cost = (Get-Process -Id (Scene).ProcessId).TotalProcessorTime.TotalMilliseconds; Start-Sleep 2; "moving cpu $([int](((Get-Process -Id (Scene).ProcessId).TotalProcessorTime.TotalMilliseconds - $cost) / 20))% of one core, memory $([int]((Get-Process -Id (Scene).ProcessId).WorkingSet64 / 1MB)) MB"
$script:Turn = 500
function State { $script:Turn++; Setting 'general.dump' $script:Turn; $rows = Get-Content "$Data\desktop-state.txt"; $map = @{ Head = $rows[0] }; foreach ($row in $rows | Select-Object -Skip 1) { if ($row -match '^(-?\d+) (-?\d+) (-?\d+) (.+)$') { $map[$Matches[4]] = @([int]$Matches[1], [int]$Matches[2], [int]$Matches[3]) } }; $map }
function Hover($name) { foreach ($try in 1..25) { $now = State; if ($now.Head -notmatch 'phase 2' -or (Is-Covered)) { Spare; Start-Sleep 5; continue }; Move-To $now[$name][0] $now[$name][1]; Start-Sleep -Milliseconds 350; $after = State; if ($after.Head -match "hover $([regex]::Escape($name))") { return $after }; Write-Host "hover $name at $($now[$name]) found $($after.Head) $(Foreground) $([bool](Is-Covered))"; [void](Shot 'hover-miss'); Move-To 1700 40; Start-Sleep -Milliseconds 700 }; $null }
function Drift($a, $b) { $sum = 0; $n = 0; foreach ($key in $a.Keys) { if ($key -ne 'Head' -and $b[$key]) { $sum += [math]::Abs($a[$key][0] - $b[$key][0]) + [math]::Abs($a[$key][1] - $b[$key][1]); $n++ } }; $sum / $n }
Add-Type @'
using System; using System.Text; using System.Runtime.InteropServices;
public static class Look { [StructLayout(LayoutKind.Sequential)] public struct R { public int l, t, r, b; } delegate bool Each(IntPtr w, IntPtr d);
[DllImport("user32.dll")] static extern bool EnumWindows(Each e, IntPtr d); [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr w); [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr w, out R r); [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr w, StringBuilder s, int n);
public static bool Menu() { bool found = false; EnumWindows((w, d) => { R r; if (IsWindowVisible(w) && GetWindowRect(w, out r) && r.r - r.l > 60 && r.b - r.t > 60) { var s = new StringBuilder(80); GetClassNameW(w, s, 80); if (s.ToString() == "#32768" || s.ToString().Contains("PopupWindowSiteBridge")) found = true; } return true; }, IntPtr.Zero); return found; } }
'@
Setting 'desktop.speed' 20; Spare; Start-Sleep 5
$free = State; $on = Hover 'Test charmap'; [void](Shot 'hover'); Check 'hovering keeps the scene' ($on -and $on.Head -match 'phase 2' -and (Drift $free $on) -lt 60) "$($on.Head) drift $([int](Drift $free $on))"
$a = State; Start-Sleep 1; $b = State; Check 'scene waits while pointing at an app' ((Drift $a $b) -lt 1) (Drift $a $b)
$x, $y, $z = $b['Test charmap']; Click $x $y; Start-Sleep -Milliseconds 60; Click $x $y; Start-Sleep 3; Check 'double-click opens the app from the scene' ([bool](Get-Process charmap -EA SilentlyContinue)); Move-To 1700 40; Start-Sleep 1
$a = State; Start-Sleep 2; $b = State; [void](Shot 'opened'); Check 'keeps moving behind an open window' ($b.Head -match 'phase 2' -and (Drift $a $b) -gt 2) "$($b.Head) $(Drift $a $b)"; Get-Process charmap -EA SilentlyContinue | Stop-Process
$info = New-Object Diagnostics.ProcessStartInfo 'pwsh'; $info.CreateNoWindow = $true; $info.UseShellExecute = $false; foreach ($part in '-NoProfile', '-Command', 'Add-Type -AssemblyName System.Windows.Forms; $form = New-Object Windows.Forms.Form; $form.WindowState = "Maximized"; $form.Text = "Cover"; $form.TopMost = $true; [void]$form.ShowDialog()') { $info.ArgumentList.Add($part) }; $cover = [Diagnostics.Process]::Start($info); foreach ($try in 1..60) { if ((State).Head -match 'covered 1') { break }; Start-Sleep -Milliseconds 100 }; $id = (Scene).ProcessId; $early = (Get-Process -Id $id).TotalProcessorTime.TotalMilliseconds; Start-Sleep -Milliseconds 600; $soon = (Get-Process -Id $id).TotalProcessorTime.TotalMilliseconds - $early; Start-Sleep 3; $late = (Get-Process -Id $id).TotalProcessorTime.TotalMilliseconds; Start-Sleep 2; $rest = (Get-Process -Id $id).TotalProcessorTime.TotalMilliseconds - $late
Check 'runs a moment longer, then stops when covered' ($soon -gt 40 -and $rest -lt 40) "$soon ms in the first 2 seconds, $rest ms after"
$a = State; Stop-Process $cover -Force; Start-Sleep 2; $b = State; Check 'continues from the same place' ($b.Head -match 'phase 2' -and (Drift $a $b) -lt 120 -and (Drift $a $b) -gt 0) "$($b.Head) $(Drift $a $b)"
Spare; Start-Sleep 3
Key 0x5B; Start-Sleep 2; $b = State; [void](Shot 'with-start'); Check 'opening Start keeps the scene' ($b.Head -match 'phase 2') $b.Head; Key 0x1B; Start-Sleep 1; Spare; Start-Sleep 3
$on = Hover 'Test control'; $x, $y, $z = $on['Test control']; Click $x $y -Right; $until = (Get-Date).AddSeconds(6); while (-not [Look]::Menu() -and (Get-Date) -lt $until) { Start-Sleep -Milliseconds 200 }; Start-Sleep -Milliseconds 700; [void](Shot 'icon-menu'); $b = State; Check 'right-click on an app opens its menu in the scene' ([Look]::Menu() -and $b.Head -match 'phase 2') $b.Head; Key 0x1B; Start-Sleep 1; Move-To 1700 40; Start-Sleep 2
$a = State; Start-Sleep 1; $b = State; Check 'moves on after the menu' ((Drift $a $b) -gt 1) (Drift $a $b)
$on = Hover 'Test notepad'; $x, $y, $z = $on['Test notepad']; [Native]::mouse_event(2, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 150; foreach ($s in 1..20) { Move-To ([int]($x + (1700 - $x) * $s / 20)) ([int]($y + (800 - $y) * $s / 20)); Start-Sleep -Milliseconds 30 }; Start-Sleep -Milliseconds 300; [Native]::mouse_event(4, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep 1
$held = (Places)['Test notepad']; Move-To 1700 40; Start-Sleep 5; [void](Shot 'pinned'); $still = (Places)['Test notepad']; Check 'dragged app stays where it was put' ([math]::Abs($held[0] - 1662) -lt 60 -and [math]::Abs($still[0] - $held[0]) -le 2 -and [math]::Abs($still[1] - $held[1]) -le 2) "$held then $still"
foreach ($try in 1..4) { Spare; Start-Sleep 4; Click 1000 14 -Right; $until = (Get-Date).AddSeconds(6); while (-not [Look]::Menu() -and (Get-Date) -lt $until) { Start-Sleep -Milliseconds 200 }; Start-Sleep -Milliseconds 600; [void](Shot 'menu'); $b = State; $open = [Look]::Menu(); Start-Sleep 2; $stays = [Look]::Menu(); if ($stays -or -not (Is-Covered)) { break } }
Check 'right-click on empty space opens the menu in the scene' ($open -and $b.Head -match 'phase 2') $b.Head
Check 'menu stays open' $stays; Key 0x1B; Start-Sleep 3; Setting 'desktop.speed' 100; $n = Spins 'after-menu'; Check 'spins again after a menu' ($n -gt 40) $n
Click 1700 300; Start-Sleep -Milliseconds 80; Click 1700 300; foreach ($i in 1..8) { Click (1690 + $i) 300; Start-Sleep -Milliseconds (120 + 13 * $i) }; $n = Spins 'after-clicks'; Check 'keeps spinning after many clicks' ($n -gt 40) $n
foreach ($pair in @(1, 'planet'), @(3, 'solar'), @(4, 'globe'), @(5, 'galaxy'), @(6, 'atom'), @(7, 'carousel'), @(8, 'helix')) { Setting 'desktop.style' $pair[0]; Start-Sleep 2; $n = Spins $pair[1]; Check "$($pair[1]) spins" ($n -gt 20) $n }
Rename-Item "$desk\Test cmd.lnk" 'Test renamed.lnk'; Spare; Start-Sleep 5
$id = (Scene).ProcessId; Stop-Process -Id $id -Force; Start-Sleep 7; $now = @(Scene); Check 'recovers when killed' ($now.Count -eq 1 -and $now[0].ProcessId -ne $id) "$($now.Count)"; [void](Shot 'recovered'); $kept = (Places)['Test notepad']; Check 'hand-placed icon survives a restart' ([math]::Abs($kept[0] - $held[0]) -le 2 -and [math]::Abs($kept[1] - $held[1]) -le 2) "$held then $kept"
$first['Test renamed'] = $first['Test cmd']; $first.Remove('Test cmd')
[void](App '--off'); Start-Sleep 4; $back = Places; [void](Shot 'off'); Check 'turning off restores every icon' ((Moved $first $back) -eq 0) "$(Moved $first $back) moved"; Check 'scene process ends' (@(Scene).Count -eq 0)
[void](App '--on'); Start-Sleep 7; Check 'comes back on' (@(Scene).Count -eq 1); Get-Process TaskbarStart | Stop-Process -Force; Start-Sleep 1; Check 'scene left icons moved' ((Moved $first (Places)) -gt 5); [void](App '--off'); Start-Sleep 7; $back = Places; Check 'restores after everything was killed' ((Moved $first $back) -eq 0) "$(Moved $first $back) moved"
[void](App '--on'); Start-Sleep 7; [void](App '--uninstall --silent'); Start-Sleep 14; $gone = Places; [void](Shot 'uninstalled'); Check 'uninstall restores every icon' ((Moved $first $gone) -eq 0) "$(Moved $first $gone) moved"
Remove-Item "$desk\Test renamed.lnk" -EA SilentlyContinue; foreach ($name in $programs) { Remove-Item "$desk\Test $name.lnk" -EA SilentlyContinue }
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
