. ./tests/Common.ps1
$wide = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'
$left, $top = if ($wide) { 543, 154 } else { 639, 294 }
$power = if ($wide) { 1304, 987 } else { 1206, 985 }
function Row($image) { $x = $left + 40; -join (0..11 | % { $image.GetPixel($x + $_ * 8, $top + 183).Name }) }
Prepare-Desktop
"install $(App '--install --startup' $Exe)"; Start-Sleep 9; Click 200 900; Start-Sleep 2
Key 0x5B; Start-Sleep 2; $before = Row (Shot 'pinned-before')
Click ($left + 80) ($top + 183) -Right; Start-Sleep 1; [void](Shot 'context'); Move-To ($left + 150) ($top + 208); Start-Sleep -Milliseconds 600; Click ($left + 150) ($top + 208); Start-Sleep 2; Move-To ($left + 400) ($top + 20); Start-Sleep 1
Check 'right-click menu item works' ((Row (Shot 'pinned-after')) -ne $before)
Key 0x1B; Key 0x1B; Start-Sleep 1; Key 0x5B; Start-Sleep 2; Click $power[0] $power[1]; Start-Sleep 1; [void](Shot 'power')
if ($wide) {
	Move-To 1300 876; Start-Sleep 1; Click 1300 880; $isLocked = $false; $until = (Get-Date).AddSeconds(8)
	while (-not $isLocked -and (Get-Date) -lt $until) { $isLocked = [bool](Get-Process LogonUI, LockApp -EA SilentlyContinue); Start-Sleep -Milliseconds 40 }
	Check 'power menu item works' $isLocked 'Lock opened the lock screen'
} else {
	Move-To 1200 905; Start-Sleep 1; Click 1200 911; Start-Sleep 3; $image = Shot 'power-clicked'; $ink = 0; $base = $image.GetPixel(1050, 808)
	foreach ($x in 0..100) { foreach ($y in 0..16) { if ([math]::Abs($image.GetPixel(1050 + $x * 2, 815 + $y * 2).R - $base.R) -gt 60) { $ink++ } } }
	Check 'power menu item works' ($ink -gt 60) "Shut down asked for a reason, $ink"
}
Get-Content "$Data\shell-1.log" | Select-String 'failed'
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
