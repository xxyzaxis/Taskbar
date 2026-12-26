. ./tests/Common.ps1
$bar = 1056; $script:Turn = 100
function Drag($from, $to) {
	Move-To $from $bar; Start-Sleep -Milliseconds 200; [Native]::mouse_event(2, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 80
	foreach ($step in 1..20) { Move-To ([int]($from + ($to - $from) * $step / 20)) $bar; Start-Sleep -Milliseconds 15 }
	Start-Sleep -Milliseconds 120; [Native]::mouse_event(4, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 700
}
function Close-To($name, $value, $wanted, $room = 3) { Check $name ([math]::Abs($value - $wanted) -le $room) "$value, expected $wanted" }
function Saved($key) { [int]((((Get-Content $Ini) -match "^$([regex]::Escape($key))=")[0]) -replace '.*=') }
function Edit { Setting 'layout.edit' ((Saved 'layout.edit') + 1); Start-Sleep 2 }
function Press($name) { $button = Find-Bar $name; if ($button) { $button.GetCurrentPattern([Windows.Automation.InvokePattern]::Pattern).Invoke(); Start-Sleep 1; $true } else { "missing $name" | Write-Host; $false } }
function Find-Bar($name) { [Windows.Automation.AutomationElement]::RootElement.FindFirst('Descendants', (New-Object Windows.Automation.AndCondition (New-Object Windows.Automation.PropertyCondition ([Windows.Automation.AutomationElement]::NameProperty), $name), (New-Object Windows.Automation.PropertyCondition ([Windows.Automation.AutomationElement]::ClassNameProperty), 'Button'))) }
Prepare-Desktop
"install $(App '--install --startup' $Exe)"; Start-Sleep 7; Click 1000 500; Start-Sleep 2
$plain = Blocks; "plain $($plain.Raw)"
(New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 1; $wide = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'; $left, $top, $gear = if ($wide) { 543, 154, @(1260, 987) } else { 639, 294, @(1162, 985) }
foreach ($try in 1..4) { Key 0x5B; Start-Sleep 2; Click $gear[0] $gear[1]; Start-Sleep 1; if (Find-Element 'StylePage2' 'AutomationIdProperty' 1) { break }; Key 0x1B; Start-Sleep 5 }
foreach ($page in 0..9) { Open-Page $page; Start-Sleep -Milliseconds 700; [void](Shot "page-$page") }
Open-Page 2; Start-Sleep 1
foreach ($name in 'Exact position', 'Spacing and alignment') { $head = Find-Element $name 'NameProperty'; if ($head) { $head.GetCurrentPattern([Windows.Automation.InvokePattern]::Pattern).Invoke() }; Start-Sleep -Milliseconds 600 }
[void](Shot 'dropdowns')
if (-not (Find-Element 'StylePage2' 'AutomationIdProperty' 1)) { Key 0x5B; Start-Sleep 2; Click $gear[0] $gear[1]; Start-Sleep 1; Open-Page 2; Start-Sleep 1 }
$go = Find-Element 'Arrange on the taskbar' 'NameProperty'; if ($go) { $go.GetCurrentPattern([Windows.Automation.InvokePattern]::Pattern).Invoke() }; Start-Sleep 3
$now = Blocks; [void](Shot 'editing'); Check 'arrange opens from settings' ($now.edit[0] -eq 1 -and $now.bar[0] -eq 1) $now.Raw; Check 'Start closes' ((Foreground) -notmatch 'Start') (Foreground)
function Edge($part) { $part[0] + $part[1] }
function Drop($name, $to, $zone) { foreach ($try in 1..3) { $now = Blocks; Drag (Middle $now[$name]) (& $to $now); if ((Saved "layout.${name}join") -eq $zone) { break }; Write-Host "ROW $name not dropped"; Start-Sleep 1 }; Blocks }
$was = $now.start[0]; Drag (Middle $now.start) 30; $now = Blocks; Check 'Start stays put' ((Saved 'layout.start') -eq 0 -and [math]::Abs($now.start[0] - $was) -le 24) "$was to $($now.start[0])"
$now = Drop 'clock' { param($n) (Edge $n.apps) + 60 } 3; [void](Shot 'clock-moved'); Close-To 'clock sticks to the right of the icons' $now.clock[0] ((Edge $now.apps) + 8)
$now = Drop 'clock' { param($n) $n.start[0] - 60 } 2; [void](Shot 'clock-left-of-icons'); Close-To 'clock sticks to the left of the icons' ((Edge $now.clock) + 8) $now.start[0]
$now = Drop 'clock' { param($n) $n.tray[0] - 50 } 4; [void](Shot 'clock-tray'); Close-To 'clock sticks to the tray' ((Edge $now.clock) + 8) $now.tray[0]
$now = Drop 'clock' { param($n) 50 } 1; [void](Shot 'clock-edge'); Close-To 'clock sticks to the left edge' $now.clock[0] 8
[void](Press 'Undo'); Check 'undo works' ((Saved 'layout.clockjoin') -eq 4) (Saved 'layout.clockjoin')
Setting 'monitor.enabled' 1; Start-Sleep 2; $now = Drop 'monitor' { param($n) (Edge $n.apps) + 40 } 3; Close-To 'monitor sticks to the icons' $now.monitor[0] ((Edge $now.apps) + 8)
$now = Drop 'clock' { param($n) (Edge $n.monitor) + 60 } 3; [void](Shot 'clock-after-monitor'); Close-To 'clock sticks to the monitor' $now.clock[0] ((Edge $now.monitor) + 8); Close-To 'monitor stays at the icons' $now.monitor[0] ((Edge $now.apps) + 8)
Drag (Middle $now.clock) ((Edge $now.apps) + 30); $now = Blocks; [void](Shot 'swapped'); Close-To 'clock swaps with the monitor' $now.clock[0] ((Edge $now.apps) + 8); Close-To 'monitor follows the clock' $now.monitor[0] ((Edge $now.clock) + 8)
$x = [int](Middle $now.monitor); Move-To $x $bar; Click $x $bar; Start-Sleep -Milliseconds 60; Click $x $bar; Start-Sleep 1; Check 'double-click puts back' ((Saved 'layout.monitorjoin') -eq 0) (Saved 'layout.monitorjoin')
Setting 'monitor.enabled' 0; Start-Sleep 1
[void](Press 'Done'); $now = Blocks; Check 'done closes it' ($now.edit[0] -eq 0 -and $now.bar[0] -eq 0) $now.Raw; [void](Shot 'arranged')
Click ([int](Middle $now.start)) $bar; Start-Sleep 2; Check 'Start still opens' ((Foreground) -match 'Start|Search') (Foreground); [void](Shot 'start-open'); Key 0x1B; Start-Sleep 1
Click ([int](Middle $now.clock)) $bar; Start-Sleep 2; [void](Shot 'clock-open'); Check 'moved clock still opens' ((Foreground) -match 'ShellExperienceHost|ShellHost|explorer') (Foreground); Key 0x1B; Start-Sleep 1
Get-Process explorer | Stop-Process -Force; Start-Sleep 11; foreach ($try in 1..10) { $again = Blocks; if ($again.tray) { break }; Start-Sleep 1 }; [void](Shot 'restarted'); Close-To 'clock survives a restart' $again.clock[0] ((Edge $again.apps) + 8)
Edit; [void](Press 'Reset'); Key 0x1B; Start-Sleep 1; $now = Blocks; Check 'Esc closes it' ($now.edit[0] -eq 0) $now.Raw
$sum = 0; foreach ($name in 'start','search','taskview','widgets','apps','clock','tray','media','monitor') { $sum += Saved "layout.$name" }; Check 'reset clears every position' ($sum -eq 0 -and (Saved 'layout.clockjoin') -eq 0) $now.Raw; [void](Shot 'reset')
Setting 'monitor.enabled' 1; Start-Sleep 3; $now = Blocks; Check 'monitor sits beside tray' ($now.monitor[0] -gt 1200 -and $now.monitor[0] + 72 -le $now.tray[0]) $now.Raw; [void](Shot 'monitor')
Setting 'island.style' 1; Start-Sleep 1; [void](Shot 'islands'); Setting 'taskbar.gap' 12; Start-Sleep 1; $gap = Blocks; Check 'icon spacing widens the row' ($gap.apps[1] -ge $now.apps[1] + 20) "$($now.apps[1]) to $($gap.apps[1])"; [void](Shot 'spacing'); Setting 'taskbar.gap' 0
Setting 'island.style' 2; Setting 'taskbar.edgeleft' 12; Setting 'taskbar.edgeright' 12; Start-Sleep 1; [void](Shot 'floating'); Setting 'island.style' 0; Setting 'taskbar.edgeleft' 0; Setting 'taskbar.edgeright' 0
Click 1000 500; Move-To 1000 400; Setting 'idle.fade' 1; Setting 'idle.opacity' 0; Start-Sleep 4; $faded = Shot 'faded'; Move-To 960 $bar; Start-Sleep 1; $shown = Shot 'awake'; $n = 0; foreach ($x in 0..150) { foreach ($y in 0..9) { if ([math]::Abs($faded.GetPixel(700 + $x * 3, 1036 + $y * 4).G - $shown.GetPixel(700 + $x * 3, 1036 + $y * 4).G) -gt 25) { $n++ } } }; Check 'fades and wakes' ($n -gt 40) $n; Setting 'idle.fade' 0
Setting 'monitor.enabled' 0; Setting 'layout.apps' 1; Setting 'layout.appsx' 300; Start-Sleep 1; [void](App '--off'); Start-Sleep 4; [void](Shot 'off'); [void](App '--on'); Start-Sleep 4; $now = Blocks; Close-To 'comes back after off' $now.apps[0] 300
Get-Content "$Data\shell-*.log" | Select-String 'failed'
Check 'no crashes logged' (@(Own-Crashes).Count -eq 0)
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
