. ./tests/Common.ps1
$wide = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'
$left, $top, $width = if ($wide) { 543, 154, 834 } else { 639, 294, 642 }
$gear = if ($wide) { 1260, 987 } else { 1162, 985 }
choco install ffmpeg-full --no-progress -y | Select-Object -Last 2
if (-not (Get-Command ffmpeg -EA SilentlyContinue)) { choco install ffmpeg --no-progress -y | Select-Object -Last 2 }
$env:Path += ';C:\ProgramData\chocolatey\bin'
Prepare-Desktop
function Glide($fromX, $fromY, $toX, $toY, $steps = 24) { foreach ($step in 0..$steps) { $t = $step / $steps; $t = $t * $t * (3 - 2 * $t); Move-To ([int]($fromX + ($toX - $fromX) * $t)) ([int]($fromY + ($toY - $fromY) * $t)); Start-Sleep -Milliseconds 14 } }

$personalize = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize'
Set-ItemProperty $personalize SystemUsesLightTheme 0
Get-Process explorer | Stop-Process -Force; Start-Sleep 9; [void](Shot 'native-dark')
Set-ItemProperty $personalize SystemUsesLightTheme 1
Get-Process explorer | Stop-Process -Force; Start-Sleep 9

$info = New-Object Diagnostics.ProcessStartInfo 'ffmpeg', "-y -f gdigrab -framerate 30 -draw_mouse 1 -video_size 1920x1080 -i desktop -c:v libx264 -preset ultrafast -crf 16 -pix_fmt yuv420p `"$Out\demo.mp4`""
$info.RedirectStandardInput = $true; $info.UseShellExecute = $false
$camera = [Diagnostics.Process]::Start($info)
(New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 3
"install $(Umbra '--install --startup' $Exe)"; Start-Sleep 5; Key 0x1B; Click 1000 400; Start-Sleep 4
Key 0x5B; Start-Sleep 2
$row = $top + $(if ($wide) { 175 } else { 185 })
Glide ($left + 60) ($row + 80) ($left + 80) $row; foreach ($column in 0..5) { Glide ($left + 80 + 96 * $column) $row ($left + 80 + 96 * [math]::Min(5, $column + 1)) $row 12; Start-Sleep -Milliseconds 260 }
Click ($left + 176) $row -Right; Start-Sleep 2; Key 0x1B; Start-Sleep 1
if ((Foreground) -notmatch 'Start|Search') { Key 0x5B; Start-Sleep 2 }
Glide ($left + 300) $row $gear[0] $gear[1]; Click $gear[0] $gear[1]; Start-Sleep 2; [void](Shot 'panel')
foreach ($page in 1, 2, 3, 2) { Glide ($left + 70) ($top + 95) ($left + 70) ($top + 95 + 37 * $page) 10; Click ($left + 70) ($top + 95 + 37 * $page); Start-Sleep 1; if ($page -eq 2) { [void](Shot 'clock-page') } }
$slider = $left + $width - 175
Glide $slider ($top + 395) $slider ($top + 395); [Native]::mouse_event(2, 0, 0, 0, [UIntPtr]::Zero); Glide $slider ($top + 395) ($slider + 60) ($top + 395) 30; Glide ($slider + 60) ($top + 395) ($slider - 40) ($top + 395) 30; [Native]::mouse_event(4, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep 1; [void](Shot 'slider')
Setting 'clock.spacing' 15
Click ($left + 42) ($top + 38); Start-Sleep 1; Key 0x1B; Start-Sleep 1
Glide 700 900 780 1056; foreach ($x in 780, 830, 875, 920, 965) { Glide $x 1056 ($x + 44) 1056 10; Start-Sleep -Milliseconds 200 }
Key 0x5B; Start-Sleep 1; foreach ($letter in 0x4E, 0x4F, 0x54, 0x45) { Key $letter; Start-Sleep -Milliseconds 160 }; Start-Sleep 3; Key 0x1B; Key 0x1B; Start-Sleep 1
Key 0x11, 0x12, 0x10, 0x55; Start-Sleep 4
Key 0x11, 0x12, 0x10, 0x55; Start-Sleep 5
$camera.StandardInput.Write('q'); [void]$camera.WaitForExit(20000)
Get-Content "$Data\*.log"; Copy-Item $Ini $Out
exit 0
