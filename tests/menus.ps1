. ./tests/Common.ps1
$wide = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'
$left, $top, $width = if ($wide) { 543, 154, 834 } else { 639, 294, 642 }
$power = if ($wide) { 1304, 987 } else { 1206, 985 }
$area = @(($power[0] - 130), ($power[1] - 190), 190, 160)
function Region($image) { $image.Clone((New-Object Drawing.Rectangle $area[0], $area[1], $area[2], $area[3]), $image.PixelFormat) }
function Differs($first, $second) { $count = 0; foreach ($x in 0..37) { foreach ($y in 0..31) { if ($first.GetPixel($x * 5, $y * 5) -ne $second.GetPixel($x * 5, $y * 5)) { $count++ } } }; $count }
function Power-Menu($tag) {
	Key 0x1B; Click 200 900; Start-Sleep 1; Key 0x5B; Start-Sleep 2; $before = Region (Shot '')
	Click $power[0] $power[1]; Start-Sleep -Milliseconds 700; $early = Region (Shot "power-$tag"); Start-Sleep 2; $late = Region (Shot "power-$tag-late")
	$script:Shown = Differs $before $late
	Check "power menu shows: $tag" ($script:Shown -gt 25) "$(Differs $before $early) then $($script:Shown)"
}
Prepare-Desktop
[void][Native]::SystemParametersInfo(0x1043, 0, [IntPtr]1, 3); Get-Process StartMenuExperienceHost | Stop-Process -Force; Start-Sleep 4
Power-Menu 'stock'; Key 0x1B; Key 0x1B
"install $(App '--install --startup' $Exe)"; Start-Sleep 9
Power-Menu 'default'; Power-Menu 'again'
Setting 'motion.menus' 0; Power-Menu 'no-menu-motion'; Setting 'motion.menus' 1
Setting 'open.style' 8; Power-Menu 'windows-style'; Setting 'open.style' 2
if ($wide) { Setting 'open.place' 1; $power[1] -= 71; $area[1] -= 71; Power-Menu 'middle'; $power[1] += 71; $area[1] += 71; Setting 'open.place' 0 }
Key 0x1B; Key 0x1B; Start-Sleep 1; Key 0x5B; Start-Sleep 2; Click ($left + 176) ($top + 180) -Right; Start-Sleep 2; [void](Shot 'context'); Key 0x1B; Key 0x1B; Start-Sleep 1
Power-Menu 'lock'; Setting 'general.dump' 1; Start-Sleep 1
Get-Content "$Data\shell-1.log"; Copy-Item "$Data\tree-1*" $Out
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
