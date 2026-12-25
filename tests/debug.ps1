. ./tests/Common.ps1
Prepare-Desktop
function Try-Shutdown($tag) {
	Key 0x1B; Key 0x1B; Click 200 900; Start-Sleep 1; Key 0x5B; Start-Sleep 2; Click 1206 985; Start-Sleep 1; Move-To 1200 905; Start-Sleep 1; Move-To 1200 911; Click 1200 911; Start-Sleep 3
	$image = Shot "try-$tag"; $ink = 0; $base = $image.GetPixel(1500, 700)
	foreach ($x in 0..100) { foreach ($y in 0..16) { $a = $image.GetPixel(1050 + $x * 2, 815 + $y * 2); $b = $image.GetPixel(1048, 806); if ([math]::Abs($a.R - $b.R) -gt 60) { $ink++ } } }
	Write-Host "RESULT $tag dialog=$($ink -gt 60) ink=$ink"; Key 0x1B; Key 0x1B; Start-Sleep 1 }
Try-Shutdown 'stock'
"install $(App '--install --startup' $Exe)"; Start-Sleep 9
Try-Shutdown 'app'
foreach ($flag in 70..74) { Setting 'general.dump' $flag; Get-Process StartMenuExperienceHost | Stop-Process -Force; Start-Sleep 6; Try-Shutdown "flag$flag" }
exit 0
