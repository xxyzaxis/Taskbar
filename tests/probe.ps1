. ./tests/Common.ps1
[void](Shot 'boot'); Prepare-Desktop
[void](Shot 'before')
"install exit $(Umbra '--install --startup' $Exe)"
Start-Sleep 6
$wide = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'
$left, $top = if ($wide) { 543, 154 } else { 639, 294 }
Key 0x1B; Start-Sleep 1; Key 0x5B; Start-Sleep 3; [void](Shot 'start')
$handle = [Native]::FindWindow('Windows.UI.Core.CoreWindow', 'Start'); "start handle $handle"
try { $root = [Windows.Automation.AutomationElement]::FromHandle($handle); "uia $($root.Current.Name) $($root.Current.ClassName)"
$root.FindAll('Descendants', [Windows.Automation.Condition]::TrueCondition) | Select -First 40 | % { "  $($_.Current.AutomationId) | $($_.Current.Name) | $($_.Current.BoundingRectangle)" } } catch { "uia error $_" }
Move-To ($left + 100) ($top + 200); Start-Sleep 1; [void](Shot 'hover')
if ($wide) { Click 1260 987 } else { Click 1162 985 }; Start-Sleep 1; [void](Shot 'panel0')
foreach ($page in 1..4) { Click ($left + 70) ($top + 95 + 37 * $page); Start-Sleep 1; [void](Shot "panel$page") }
Setting 'general.dump' 1; Start-Sleep 2
Click ($left + 42) ($top + 38); Start-Sleep 1; [void](Shot 'back')
Key 0x1B; Start-Sleep 1
Key 0x5B; Start-Sleep 2; if ($wide) { Click 1304 987 } else { Click 1206 985 }; Start-Sleep 1; [void](Shot 'power'); Key 0x1B; Start-Sleep 1; Key 0x1B; Start-Sleep 1
Key 0x5B; Start-Sleep 2; Key 0x4E; Start-Sleep -Milliseconds 300; Key 0x4F; Start-Sleep 4; [void](Shot 'search'); Setting 'general.dump' 2; Start-Sleep 2; Key 0x1B; Key 0x1B; Start-Sleep 1
Copy-Item "$Data\*" $Out
Get-Content "$Data\*.log"
exit 0
