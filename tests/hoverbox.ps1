. ./tests/Common.ps1
Prepare-Desktop
"install $(App '--install' $Exe)"; Start-Sleep 8; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 1; Click 1000 500
Setting 'native.seconds' 1; Setting 'clock.timesize' 18; Setting 'clock.datesize' 14; Setting 'clock.align' 1; Setting 'clock.dateformat' 'ddd, d MMM yyyy'; Start-Sleep 2
$n = 0; foreach ($case in @(0, 0, 0), @(1, 0, 0), @(1, 1, 0), @(0, 0, 2)) { $n++; Setting 'clock.position' $case[0]; Setting 'clock.bell' $case[1]; Setting 'layout.clock' $case[2]; Setting 'layout.clockx' 300; Start-Sleep 2; Setting 'layout.edit' (100 + $n); Start-Sleep 2; $now = Blocks; [void](Shot "edit-$n"); Setting 'layout.edit' (200 + $n); Start-Sleep 1; Move-To ([int](Middle $now.clock)) 1056; Start-Sleep 1; [void](Shot "hover-$n"); Write-Host "ROW $n clock $($now.clock)"; Move-To 1000 500; Start-Sleep 1 }
exit 0
