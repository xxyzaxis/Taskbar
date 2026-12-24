. ./tests/Common.ps1
Prepare-Desktop
"install $(App '--install --startup' $Exe)"; Start-Sleep 7; Click 1000 500; Start-Sleep 3
[void](Shot 'tray')
Setting 'clock.position' 1; Start-Sleep 2; Move-To 1000 500; $first = Shot 'centered'
Setting 'general.dump' 1; Start-Sleep 1; Copy-Item "$Data\tree-0*" $Out
Start-Process notepad; Start-Process charmap; Start-Sleep 5; [void](Shot 'centered-more-apps')
$notes = Get-Process notepad, charmap -EA SilentlyContinue; $notes | Stop-Process -Force; Start-Sleep 3; [void](Shot 'centered-fewer-apps')
$text = Find-Element 'NotificationCenterButton'; if ($text) { $area = $text.Current.BoundingRectangle; "clock at $area"; Click ([int]($area.X + 30)) 1056; Start-Sleep 3; [void](Shot 'clicked'); Key 0x1B; Start-Sleep 2 }
Setting 'clock.bell' 1; Start-Sleep 1; [void](Shot 'centered-bell'); Setting 'clock.bell' 0
Setting 'clock.dateformat' 'dddd, d MMMM yyyy'; Start-Sleep 1; [void](Shot 'centered-long'); Setting 'clock.dateformat' 'd MMMM yyyy'; Start-Sleep 1
Setting 'taskbar.align' 0; Start-Sleep 5; [void](Shot 'centered-left'); Setting 'taskbar.align' -1; Start-Sleep 5
Get-Process explorer | Stop-Process -Force; Start-Sleep 11; Key 0x1B; Start-Sleep 12; Start-Sleep 1; Move-To 1000 500; [void](Shot 'centered-restarted')
$cpu = (Get-Process explorer | Measure-Object { $_.TotalProcessorTime.TotalMilliseconds } -Sum).Sum; Start-Sleep 10
Write-Host "explorer CPU $((Get-Process explorer | Measure-Object { $_.TotalProcessorTime.TotalMilliseconds } -Sum).Sum - $cpu) ms in 10 s"
[void](App '--off'); Start-Sleep 4; [void](Shot 'off')
Get-Content "$Data\shell-0.log"
exit 0
