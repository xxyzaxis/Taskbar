param([switch]$Previous, [switch]$Stock, [switch]$Search)
. ./tests/Common.ps1
$wide = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'
$left, $top = if ($wide) { 543, 154 } else { 639, 294 }
choco install ffmpeg-full --no-progress -y | Select-Object -Last 1
$env:Path += ';C:\ProgramData\chocolatey\bin'
Prepare-Desktop
$program = if ($Previous) { "$PWD\dist\old\Umbra-$(if ($wide) { 'arm64' } else { 'x64' }).exe" } else { $Exe }
if ($Stock) {
	Set-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize' SystemUsesLightTheme 0
	Get-Process explorer, StartMenuExperienceHost, SearchHost -EA SilentlyContinue | Stop-Process -Force; Start-Sleep 8; Key 0x1B; Click 1000 500; Start-Sleep 3
} else { "install $(App '--install --startup' $program)"; Start-Sleep 6; Key 0x1B; Click 1000 500; Start-Sleep 5 }
function Record($name, $block) {
	$info = New-Object Diagnostics.ProcessStartInfo 'ffmpeg', "-y -f gdigrab -framerate 60 -draw_mouse 0 -video_size 1920x1080 -i desktop -c:v libx264 -preset ultrafast -crf 10 -pix_fmt yuv420p `"$Out\$name.mp4`""
	$info.RedirectStandardInput = $true; $info.UseShellExecute = $false
	$camera = [Diagnostics.Process]::Start($info); Start-Sleep 2
	& $block
	$camera.StandardInput.Write('q'); [void]$camera.WaitForExit(15000)
}
if ($Search) { Record 'search' { foreach ($pass in 1..30) { Key 0x5B; Start-Sleep -Milliseconds 800; Key 0x4E; Start-Sleep -Milliseconds $(if ($pass -eq 1) { 2500 } else { 700 }); Key 0x1B; Key 0x1B; Start-Sleep -Milliseconds 500 } }; exit 0 }
$tile = ($left + 80), ($top + $(if ($wide) { 180 } else { 183 }))
Key 0x5B; Start-Sleep 2; Move-To ($left + 400) ($top + 20); Start-Sleep 1
Record 'tile' { foreach ($pass in 1..3) { foreach ($y in -36..40) { Move-To $tile[0] ($tile[1] + $y); Start-Sleep -Milliseconds 16 } } }
Key 0x1B; Start-Sleep 1
Record 'tray' { foreach ($pass in 1..3) { foreach ($step in 0..60) { Move-To (1760 + 2 * $step) 1056; Start-Sleep -Milliseconds 16 } } }
Move-To 1000 500
Record 'search' { foreach ($pass in 1..12) { Key 0x5B; Start-Sleep 1; Key 0x4E; Start-Sleep -Milliseconds $(if ($pass -eq 1) { 2500 } else { 900 }); Key 0x1B; Key 0x1B; Start-Sleep 1 } }
exit 0
