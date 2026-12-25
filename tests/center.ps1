. ./tests/Common.ps1
Prepare-Desktop
"install $(App '--install --startup' $Exe)"; Start-Sleep 7; Click 1000 500; Start-Sleep 3
$script:Turn = 0
function Layout($tag, $left = 3) {
	Start-Sleep 1; $last = ''
	foreach ($try in 1..7) {
		Start-Sleep 1; $script:Turn++; Setting 'general.dump' $script:Turn; Start-Sleep -Milliseconds 400
		$line = Get-Content "$Data\shell-0.log" | Select-String 'icons (-?\d+) (-?\d+) clock (-?\d+) (-?\d+) screen (\d+)' | Select-Object -Last 1
		if ($line.Matches[0].Value -eq $last) { break }
		$last = $line.Matches[0].Value
	}
	$n = $line.Matches[0].Groups[1..5] | % { [int]$_.Value }; $image = Shot $tag
	$script:Icons = $n[0], $n[1]; $script:Clock = $n[2], $n[3]; $script:Middle = $n[4] / 2; Write-Host "$tag icons $($n[0])-$($n[1]) clock $($n[2])-$($n[3]) screen $($n[4])"
	$scale = $image.Width / $n[4]; $top = $image.Height - [int](48 * $scale); $ink = 0
	for ($x = [int]($n[2] * $scale); $x -lt [int]($n[3] * $scale); $x++) { for ($y = $top + 6; $y -lt $image.Height - 6; $y++) { $c = $image.GetPixel($x, $y); if ($c.R -gt 235 -and $c.G -gt 235 -and $c.B -gt 235) { $ink++ } } }
	if ($ink -le 100 -and $left -gt 1) { return Layout $tag ($left - 1) }
	Check "clock visible in $tag" ($ink -gt 100) $ink
}
function Near($name, $value, $wanted) { Check $name ([math]::Abs($value - $wanted) -le 2) "$value, expected $wanted" }
function Group-Center { if ($Clock[0] -gt $Icons[0]) { ($Icons[0] + 10 + $Clock[1]) / 2 } else { ($Clock[0] + $Icons[1] - 10) / 2 } }
Setting 'clock.position' 1; Layout 'group'; Near 'group is centered' (Group-Center) $Middle; Near 'gap to icons' ($Clock[0] - $Icons[1]) 8
Start-Process notepad; Start-Process charmap; Start-Sleep 4; Layout 'more-apps'; Near 'centered with more apps' (Group-Center) $Middle; Near 'gap with more apps' ($Clock[0] - $Icons[1]) 8
Get-Process notepad, charmap -EA SilentlyContinue | Stop-Process -Force; Start-Sleep 2; Layout 'fewer-apps'; Near 'centered with fewer apps' (Group-Center) $Middle
Setting 'clock.offsetx' 40; Layout 'gap40'; Near 'custom gap' ($Clock[0] - $Icons[1]) 48; Near 'centered with custom gap' (Group-Center) $Middle; Setting 'clock.offsetx' 0
Setting 'clock.side' 1; Layout 'left-side'; Near 'clock on the left' ($Icons[0] - $Clock[1]) 8; Near 'centered on the left' (Group-Center) $Middle; Setting 'clock.side' 0
Setting 'clock.anchor' 1; Layout 'icons-only'; Near 'icons centered' (($Icons[0] + $Icons[1]) / 2) $Middle
Setting 'clock.anchor' 2; Layout 'clock-only'; Near 'clock centered' (($Clock[0] + $Clock[1]) / 2) $Middle; Setting 'clock.anchor' 0
Setting 'taskbar.shift' 150; Layout 'shifted'; Near 'moved by 150' (Group-Center) ($Middle + 150); Setting 'taskbar.shift' 0
Setting 'taskbar.edgeright' 120; Setting 'taskbar.edgeleft' 80; Layout 'edges'; Near 'centered with edges' (Group-Center) $Middle; Setting 'taskbar.edgeright' 0; Setting 'taskbar.edgeleft' 0
Setting 'clock.dateformat' 'dddd, d MMMM yyyy'; Layout 'long-date'; Near 'centered with long date' (Group-Center) $Middle; Setting 'clock.dateformat' 'd MMMM yyyy'
[void][Native]::SystemParametersInfo(0x9F, 2, [IntPtr]::Zero, 1); Start-Sleep 4; Layout 'scale-150'; Near 'centered at 150% scale' (Group-Center) $Middle; Near 'gap at 150% scale' ($Clock[0] - $Icons[1]) 8
[void][Native]::SystemParametersInfo(0x9F, 0, [IntPtr]::Zero, 1); Start-Sleep 4
Get-Process explorer | Stop-Process -Force; Start-Sleep 10; Key 0x1B; Layout 'restarted'; Near 'centered after restart' (Group-Center) $Middle; Near 'gap after restart' ($Clock[0] - $Icons[1]) 8
[void](App '--off'); Start-Sleep 4; [void](Shot 'off')
Get-Content "$Data\shell-0.log" | Select-String 'failed'
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
