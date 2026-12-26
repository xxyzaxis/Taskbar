. ./tests/Common.ps1
$script = @'
Add-Type -AssemblyName System.Windows.Forms
$folder = $args[0]; $forms = @(); $timer = New-Object Windows.Forms.Timer; $timer.Interval = 40
$timer.Add_Tick({ try { $want = [int][IO.File]::ReadAllText("$folder\want.txt") } catch { return }; while ($script:forms.Count -lt $want) { $form = New-Object Windows.Forms.Form; $form.Text = "Window $($script:forms.Count + 1)"; $form.StartPosition = 'Manual'; $form.Location = New-Object Drawing.Point 1200, 100; $form.Size = New-Object Drawing.Size 300, 200; $form.Show(); $script:forms += $form }; while ($script:forms.Count -gt $want) { $script:forms[-1].Close(); $script:forms = @($script:forms | Select-Object -SkipLast 1) } })
$timer.Start(); [Windows.Forms.Application]::Run()
'@
Set-Content "$Out\crowd-windows.ps1" $script; [IO.File]::WriteAllText("$Out\want.txt", '0')
function Rects { $script:Turn++; Setting 'general.dump' $script:Turn; Start-Sleep -Milliseconds 100; $line = (Get-Content "$Data\shell-0.log" | Select-String 'actual icons' | Select-Object -Last 1).Line; $found = @{ Line = $line; First = 0; Last = 0; Clock = 0 }; if ($line -match 'icons (-?\d+) (-?\d+)') { $found.First = [int]$Matches[1]; $found.Last = [int]$Matches[2] }; if ($line -match 'clock (-?\d+) (-?\d+)') { $found.Clock = [int]$Matches[1] }; $found }
function Want($count) { foreach ($try in 1..30) { try { Want $count; break } catch { Start-Sleep -Milliseconds 15 } } }
Prepare-Desktop
"install $(App '--install' $Exe)"; Start-Sleep 8; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 1; Click 1000 500
$info = New-Object Diagnostics.ProcessStartInfo 'pwsh'; $info.CreateNoWindow = $true; $info.UseShellExecute = $false; foreach ($part in '-NoProfile', '-File', "$Out\crowd-windows.ps1", "$Out") { $info.ArgumentList.Add($part) }; $maker = [Diagnostics.Process]::Start($info); Start-Sleep 3
Setting 'clock.position' 1; Setting 'native.combine' 2; Setting 'native.seconds' 1; Start-Sleep 3
$rest = Rects; $gap = $rest.Clock - $rest.Last; Write-Host "ROW start $($rest.First)-$($rest.Last) clock $($rest.Clock) gap $gap $($rest.Line)"
$random = New-Object Random 7; $bad = @()
foreach ($round in 1..26) {
	$count = $random.Next(0, 9); foreach ($quick in 1..$random.Next(1, 4)) { Want ($random.Next(0, 9)); Start-Sleep -Milliseconds $random.Next(40, 500) }
	Want $count; Start-Sleep -Milliseconds 1900; $now = Rects; $off = [math]::Round($now.Clock - $now.Last - $gap, 1)
	if ([math]::Abs($off) -gt 3) { $bad += "round $round with $count windows off by $off"; if ($bad.Count -le 2) { [void](Shot "stale-$round") }; Start-Sleep 3; $again = Rects; Write-Host "ROW stale $off, 3 s later $([math]::Round($again.Clock - $again.Last - $gap, 1)), last $($now.Last) clock $($now.Clock)" }
}
Check 'clock follows the icons' (-not $bad) ($bad -join '; ')
Stop-Process $maker -Force -EA SilentlyContinue
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
