. ./tests/Common.ps1
function Clock-Now { foreach ($try in 1..8) { $now = Blocks; if ($now.clock) { return $now }; Write-Host "ROW no clock in: $($now.Raw)"; Start-Sleep 1 }; $now }
Prepare-Desktop
Add-Type -Name Paper -Namespace Wall -MemberDefinition '[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern bool SystemParametersInfo(int a, int b, string c, int d);'
$dark = New-Object Drawing.Bitmap 64, 64; $draw = [Drawing.Graphics]::FromImage($dark); $draw.Clear([Drawing.Color]::FromArgb(20, 40, 80)); $draw.Dispose(); $dark.Save("$Out\dark.bmp", [Drawing.Imaging.ImageFormat]::Bmp); [void][Wall.Paper]::SystemParametersInfo(20, 0, (Resolve-Path "$Out\dark.bmp").Path, 3)
"install $(App '--install' $Exe)"; Start-Sleep 8; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 1; Click 1000 500
Setting 'native.seconds' 1; Setting 'clock.timesize' 18; Setting 'clock.datesize' 14; Setting 'clock.align' 1; Setting 'clock.dateformat' 'ddd, d MMM yyyy'
if ($env:LOOSE) { Setting 'layout.clock' 2; Setting 'layout.clockx' 300 } else { Setting 'clock.position' 1 }
Start-Sleep 3; if ((Foreground) -match 'StartMenuExperienceHost|SearchHost') { Key 0x1B; Start-Sleep 1 }; Click 1000 500; Start-Sleep 2; $now = Clock-Now; $left = $now.clock[0]; $right = $left + $now.clock[1]; $from = [math]::Max($left - 40, $now.apps[0] + $now.apps[1] + 1)
foreach ($try in 1..5) {
	Move-To 1000 500; Start-Sleep 1; $still = Shot 'still'; $first = -1; $last = -1
	for ($step = 60; $step -ge 0; $step -= 4) { Move-To ([int](Middle $now.clock) + $step) 1056; Start-Sleep -Milliseconds 30 }; Start-Sleep 1; $over = Shot 'hover'
	for ($x = $from; $x -lt [math]::Min(1919, $right + 80); $x++) { if ([math]::Abs($still.GetPixel($x, 1074).G - $over.GetPixel($x, 1074).G) -gt 3) { if ($first -lt 0) { $first = $x }; $last = $x } }
	$then = $now; $now = Clock-Now; $left = $now.clock[0]; $right = $left + $now.clock[1]; $from = [math]::Max($left - 40, $now.apps[0] + $now.apps[1] + 1)
	if ($first -ge 0 -and $then.clock[0] -eq $now.clock[0]) { break }; Write-Host "ROW try $try hover $first-$last, clock from $($then.clock[0]) to $($now.clock[0])"
}
Check 'hover box hugs the clock' ([math]::Abs($left - $first) -le 12 -and [math]::Abs($last - $right) -le 12) "hover $first-$last clock $left-$right"
Click ([int](Middle $now.clock)) 1056; $watch = [Diagnostics.Stopwatch]::StartNew(); while ($watch.ElapsedMilliseconds -lt 12000 -and (Foreground) -notmatch 'ShellExperienceHost|ShellHost') { Start-Sleep -Milliseconds 200 }; $spent = $watch.ElapsedMilliseconds; Start-Sleep 1; [void](Shot 'opened'); Check 'clock still opens' ((Foreground) -match 'ShellExperienceHost|ShellHost') "$(Foreground) after $spent ms"; Key 0x1B
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
