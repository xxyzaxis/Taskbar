. ./tests/Common.ps1
Prepare-Desktop
function Try-Shutdown($tag) {
	Key 0x1B; Key 0x1B; Click 200 900; Start-Sleep 1; Key 0x5B; Start-Sleep 2; Click 1206 985; Start-Sleep -Milliseconds 900; Click 1200 911; Start-Sleep 2
	$image = Shot "try-$tag"; $light = 0
	$base = $image.GetPixel(1500, 920); foreach ($x in 0..8) { if ($image.GetPixel(1340 + $x * 10, 920) -eq $image.GetPixel(1340, 920)) { $light++ } }
	Write-Host "RESULT $tag dialog=$($light -ge 7)"; Key 0x1B; Key 0x1B; Start-Sleep 1 }
Try-Shutdown 'stock'
"install $(App '--install --startup' $Exe)"; Start-Sleep 9
Try-Shutdown 'app'
Setting 'open.style' 8; Try-Shutdown 'windows-motion'; Setting 'motion.enabled' 0; Try-Shutdown 'no-motion'; Setting 'motion.enabled' 1; Setting 'open.style' 2
Setting 'outline.menus' 0; Try-Shutdown 'no-outline'; Setting 'outline.menus' 1
foreach ($flag in 77, 78, 79) { Setting 'general.dump' $flag; Get-Process StartMenuExperienceHost | Stop-Process -Force; Start-Sleep 6; Try-Shutdown "flag$flag" }
Get-Content "$Data\shell-1.log"
exit 0
