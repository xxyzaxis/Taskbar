. ./tests/Common.ps1
Prepare-Desktop
"install exit $(Umbra '--install --startup' $Exe)"
Start-Sleep 6; Key 0x1B; Start-Sleep 1
Setting 'general.dump' 1; Start-Sleep 2; [void](Shot 'one')
Copy-Item "$Data\*" $Out
$wide = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'
$left, $top = if ($wide) { 543, 154 } else { 639, 294 }
Key 0x5B; Start-Sleep 3; [void](Shot 'start')
if ($wide) { Click 1260 987 } else { Click 1162 985 }; Start-Sleep 1
foreach ($page in 2, 3, 0) { Click ($left + 70) ($top + 95 + 37 * $page); Start-Sleep 1; [void](Shot "panel$page") }
Key 0x1B; Start-Sleep 1
Get-Process explorer | Stop-Process -Force; Start-Sleep 12
[void](Shot 'two')
Setting 'clock.align' 2; Setting 'clock.offsety' -4; Setting 'clock.font' 'Segoe UI Variable Text'; Setting 'clock.timesize' 16; Setting 'taskbar.blur' 1; Start-Sleep 1; [void](Shot 'three')
"off $(Umbra '--off')"; Start-Sleep 4; [void](Shot 'four')
Get-Content "$Data\*.log"
exit 0
