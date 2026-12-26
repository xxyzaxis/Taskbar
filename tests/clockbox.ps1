. ./tests/Common.ps1
function Ink($image, $from, $to) {
	$scale = $script:Scale; $top = $image.Height - [int](46 * $scale); $first = -1; $last = -1
	for ($x = [int]($from * $scale); $x -lt [int]($to * $scale) -and $x -lt $image.Width; $x++) { $hit = 0; for ($y = $top; $y -lt $image.Height - 3; $y++) { $c = $image.GetPixel($x, $y); if ($c.R -gt 200 -and $c.G -gt 200 -and $c.B -gt 200) { $hit++ } }; if ($hit -gt 0) { if ($first -lt 0) { $first = $x }; $last = $x } }
	@([int]($first / $scale), [int]($last / $scale))
}
Prepare-Desktop
Add-Type -Name Paper -Namespace Wall -MemberDefinition '[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern bool SystemParametersInfo(int a, int b, string c, int d);'
$black = New-Object Drawing.Bitmap 64, 64; $black.Save("$Out\black.bmp", [Drawing.Imaging.ImageFormat]::Bmp); [void][Wall.Paper]::SystemParametersInfo(20, 0, (Resolve-Path "$Out\black.bmp").Path, 3)
"install $(App '--install' $Exe)"; Start-Sleep 8; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 1; Click 1000 500; $script:Scale = 1
Setting 'clock.position' 1; Setting 'native.seconds' 1; Setting 'native.combine' 2; Start-Sleep 3
$n = 0
foreach ($case in @('12', '11', 0, 'd MMMM yyyy'), @('18', '14', 1, 'ddd, d MMM yyyy'), @('18', '14', 0, 'ddd, d MMM yyyy'), @('18', '14', 2, 'ddd, d MMM yyyy'), @('18', '9', 1, 'yyyy-MM-dd'), @('16', '14', 1, 'dddd, d MMMM')) {
	$n++; Setting 'clock.timesize' $case[0]; Setting 'clock.datesize' $case[1]; Setting 'clock.align' $case[2]; Setting 'clock.dateformat' $case[3]; Start-Sleep 3
	$now = Blocks; $box = $now.clock; $image = Shot "case-$n"; $seen = Ink $image ($now.apps[0] + $now.apps[1] + 1) ($box[0] + $box[1] + 60)
	Check "clock box fits text $($case -join ' ')" ($seen[0] -ge $box[0] - 3 -and $seen[1] -le $box[0] + $box[1] + 3 -and $seen[0] -le $box[0] + 14 -and $seen[1] -ge $box[0] + $box[1] - 16) "text $($seen -join '-') box $($box[0])-$($box[0] + $box[1]) apps end $($now.apps[0] + $now.apps[1])"
}
Setting 'layout.clock' 2; Setting 'layout.clockx' 300; Start-Sleep 2; $now = Blocks; $box = $now.clock; $image = Shot 'loose'; $seen = Ink $image ($box[0] - 7) ($box[0] + $box[1] + 60); Check 'loose clock box fits text' ($seen[0] -ge $box[0] - 3 -and $seen[1] -le $box[0] + $box[1] + 3) "text $($seen -join '-') box $($box[0])-$($box[0] + $box[1])"
Setting 'general.dump' 999; Start-Sleep 1; Get-Content (Get-ChildItem "$Data\tree-0*.txt" | Select-Object -First 1) | Select-String 'InnerTextBlock|OmniButton|DateTime|Clock' -Context 3, 1 | Select-Object -First 12 | % { Write-Host "TREE $($_ -replace '\r?\n', ' // ')" }
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
