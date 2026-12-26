. ./tests/Common.ps1
$script = @'
Add-Type -AssemblyName System.Windows.Forms
$folder = $args[0]; $forms = @(); $timer = New-Object Windows.Forms.Timer; $timer.Interval = 40
$timer.Add_Tick({ $want = @(Get-ChildItem $folder -Name).Count; while ($script:forms.Count -lt $want) { $form = New-Object Windows.Forms.Form; $form.Text = "Window $($script:forms.Count + 1)"; $form.StartPosition = 'Manual'; $form.Location = New-Object Drawing.Point 1200, 100; $form.Size = New-Object Drawing.Size 300, 200; $form.Show(); $script:forms += $form; $form.WindowState = 'Minimized' }; while ($script:forms.Count -gt $want) { $script:forms[-1].Close(); $script:forms = @($script:forms | Select-Object -SkipLast 1) } })
$timer.Start(); [Windows.Forms.Application]::Run()
'@
Set-Content "$Out\crowd-windows.ps1" $script; New-Item -ItemType Directory "$env:TEMP\wins" -Force | Out-Null
function Rects { $script:Turn++; Setting 'general.dump' $script:Turn; Start-Sleep -Milliseconds 100; $line = (Get-Content "$Data\shell-0.log" | Select-String 'actual icons' | Select-Object -Last 1).Line; $found = @{ Line = $line; First = 0; Last = 0; Clock = 0 }; if ($line -match 'icons (-?\d+) (-?\d+)') { $found.First = [int]$Matches[1]; $found.Last = [int]$Matches[2] }; if ($line -match 'clock (-?\d+) (-?\d+)') { $found.Clock = [int]$Matches[1] }; $found }
function Want($count) { foreach ($n in 1..12) { $file = "$env:TEMP\wins\w$n"; if ($n -le $count) { if (-not (Test-Path $file)) { [void](New-Item $file) } } elseif (Test-Path $file) { Remove-Item $file } } }
Prepare-Desktop
"install $(App '--install' $Exe)"; Start-Sleep 8; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 1; Click 1000 500
$info = New-Object Diagnostics.ProcessStartInfo 'pwsh'; $info.CreateNoWindow = $true; $info.UseShellExecute = $false; foreach ($part in '-NoProfile', '-File', "$Out\crowd-windows.ps1", "$env:TEMP\wins") { $info.ArgumentList.Add($part) }; $maker = [Diagnostics.Process]::Start($info); Start-Sleep 3
Setting 'clock.position' 1; Setting 'native.combine' 2; Setting 'native.seconds' 1; Start-Sleep 3
$rest = Rects; $gap = $rest.Clock - $rest.Last; Write-Host "ROW start $($rest.First)-$($rest.Last) clock $($rest.Clock) gap $gap $($rest.Line)"
$random = New-Object Random 7; $bad = @()
foreach ($round in 1..24) {
	$count = $random.Next(0, 9); $hops = $random.Next(0, 3)
	for ($hop = 0; $hop -lt $hops; $hop++) { $some = $random.Next(0, 9); $wait = $random.Next(40, 500); Want $some; Start-Sleep -Milliseconds $wait }
	Want $count; Start-Sleep -Milliseconds 1900; $now = Rects; $off = $now.Clock - $now.Last - $gap; if ([math]::Abs($off) -gt 3) { Write-Host "ROW $round moving, off $off $($now.Line)"; Start-Sleep 1; $now = Rects; $off = $now.Clock - $now.Last - $gap }; Write-Host "ROW $round $count windows off $off $($now.Line)"
	if ([math]::Abs($off) -gt 3) { $bad += "round $round off by $off"; if ($bad.Count -le 2) { [void](Shot "stale-$round") } }
}
Check 'clock follows the icons' (-not $bad) ($bad -join '; ')
Check 'no needless corrections' (-not (Get-Content "$Data\shell-0.log" | Select-String 'corrected')) ((Get-Content "$Data\shell-0.log" | Select-String 'corrected' | Select-Object -First 5) -join '; ')
if ($env:BUILD -eq 'inside') {
	Want 3; Start-Sleep 3; Setting 'clock.linegap' 6; Start-Sleep 5; $now = Rects; $off = $now.Clock - $now.Last; [void](Shot 'misread'); Check 'corrects misread icons' ($off -ge 4 -and $off -le 14) "gap $off $($now.Line)"
	Check 'correction was needed' ([bool](Get-Content "$Data\shell-0.log" | Select-String 'corrected')) ((Get-Content "$Data\shell-0.log" | Select-String 'corrected' | Select-Object -First 5) -join '; ')
	Setting 'clock.linegap' 5; Start-Sleep 3; foreach ($count in 8, 2, 6) { Want $count; Start-Sleep 4; $now = Rects; $off = $now.Clock - $now.Last; Check "catches up without layout events, $count windows" ($off -ge 4 -and $off -le 14) "gap $off $($now.Line)" }
}
Stop-Process $maker -Force -EA SilentlyContinue
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
