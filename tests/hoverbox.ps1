. ./tests/Common.ps1
Prepare-Desktop
Add-Type -Name Paper -Namespace Wall -MemberDefinition '[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern bool SystemParametersInfo(int a, int b, string c, int d);'
if ($env:DARK) { $black = New-Object Drawing.Bitmap 64, 64; $black.Save("$Out\black.bmp", [Drawing.Imaging.ImageFormat]::Bmp); [void][Wall.Paper]::SystemParametersInfo(20, 0, (Resolve-Path "$Out\black.bmp").Path, 3) }
"install $(App '--install' $Exe)"; Start-Sleep 8; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 1; Click 1000 500
Setting 'native.seconds' 1; Setting 'clock.timesize' 18; Setting 'clock.datesize' 14; Setting 'clock.align' 1; Setting 'clock.dateformat' 'ddd, d MMM yyyy'; Start-Sleep 2
$n = 0; foreach ($case in $(if ($env:LOOSE) { ,@(0, 0, 2) } else { @(1, 0, 0), @(1, 1, 0), @(0, 0, 2) })) {
	$n++; Setting 'clock.position' $case[0]; Setting 'clock.bell' $case[1]; Setting 'layout.clock' $case[2]; Setting 'layout.clockx' 300; Start-Sleep 2; Setting 'layout.edit' (100 + $n); Start-Sleep 2; [void](Shot "edit-$n"); Setting 'layout.edit' (200 + $n); Start-Sleep 1; $now = Blocks
	Click 1000 500; Start-Sleep 1; $still = Shot "still-$n"; foreach ($step in 12, 6, 3, 0) { Move-To ([int](Middle $now.clock) + $step) 1056; Start-Sleep -Milliseconds 120 }; Start-Sleep 1; $over = Shot "hover-$n"; $first = -1; $last = -1
	for ($x = $now.clock[0] - 60; $x -lt [math]::Min(1919, $now.clock[0] + $now.clock[1] + 80); $x++) { if ([math]::Abs($still.GetPixel($x, 1074).G - $over.GetPixel($x, 1074).G) -gt 3) { if ($first -lt 0) { $first = $x }; $last = $x } }
	Setting 'general.dump' (700 + $n); Start-Sleep -Milliseconds 700; Get-ChildItem "$Data\tree-0*.txt" | % { Get-Content $_ } | Select-String 'OmniButton#NotificationCenterButton' -Context 0, 3 | % { Write-Host "ROW tree $($_ -replace '\r?\n', ' // ')" }
	Write-Host "ROW $n clock $($now.clock[0])-$($now.clock[0] + $now.clock[1]) hover $first-$last"
	if ($case[2] -or ($case[0] -and -not $case[1])) { Check "hover box $n hugs the clock" ([math]::Abs($now.clock[0] - $first) -le 12 -and [math]::Abs($last - $now.clock[0] - $now.clock[1]) -le 12) "hover $first-$last" }
}
Setting 'clock.position' 1; Setting 'layout.clock' 0; Start-Sleep 2; $now = Blocks; Click ([int](Middle $now.clock)) 1056; Start-Sleep 2; Check 'clock still opens' ((Foreground) -match 'ShellExperienceHost|ShellHost') (Foreground); Key 0x1B
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
