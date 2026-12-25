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
Setting 'outline.start' 1; Power-Menu 'outlined'
Setting 'outline.color' '#4CC2FF'; Setting 'outline.strength' 80; Setting 'outline.size' 2; Power-Menu 'blue'
Key 0x1B; Key 0x1B; Start-Sleep 1; Key 0x5B; Start-Sleep 2; Click ($left + 176) ($top + 180) -Right; Start-Sleep 2; [void](Shot 'context'); Key 0x1B; Key 0x1B; Start-Sleep 1
Setting 'outline.color' ''; Setting 'outline.strength' 22; Setting 'outline.size' 1
Key 0x5B; Start-Sleep 2; Click ($power[0] - 44) $power[1]; Start-Sleep 2; [void](Shot 'panel'); Click ($left + 70) ($top + 169); Start-Sleep 1; Click ($left + $width - 110) ($top + 275); Start-Sleep 1; [void](Shot 'dropdown'); Key 0x1B; Key 0x1B
Get-Content "$Data\shell-1.log"
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
