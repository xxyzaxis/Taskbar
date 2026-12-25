param([int]$Flag = 0, [int]$Rounds = 20, [int]$Wait = 500, [switch]$Stock)
. ./tests/Common.ps1
Prepare-Desktop
if (-not $Stock) { "install $(App '--install --startup' $Exe)"; Start-Sleep 8 }; Click 200 900
if ($Flag) { Setting 'general.dump' $Flag }
$missing = 0; $began = Get-Date
$wide = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'; $gear = if ($wide) { 1260, 987 } else { 1162, 985 }
foreach ($round in 1..$Rounds) {
	Get-Process StartMenuExperienceHost -EA SilentlyContinue | % { [void][Native]::TerminateProcess([Native]::OpenProcess(1, $false, $_.Id), 0) }
	Start-Sleep -Milliseconds ($Wait + 90 * ($round % 9)); Key 0x5B; Start-Sleep -Milliseconds 1900
	if ((Foreground) -notmatch 'Start|Search') { continue }
	foreach ($try in 1..5) {
		$image = Shot ''; $ink = 0; foreach ($x in -8..8) { foreach ($y in -7..7) { if ($image.GetPixel($gear[0] + $x, $gear[1] + $y).R -gt 120) { $ink++ } } }
		if ($Stock -or $ink -ge 12) { break }
		Start-Sleep -Milliseconds 900
	}
	if (-not $Stock -and $ink -lt 12) { $missing++; if ($missing -le 3) { [void](Shot "missing-$round") } }
	Key 0x1B; Start-Sleep -Milliseconds 300
}
$faults = @(Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error'; StartTime = $began } -EA SilentlyContinue)
Check 'Start never crashes while loading' ($faults.Count -eq 0) $faults.Count
$faults | % { ($_.Message -split "`n" | Select-String 'module name|Exception code|offset') -join ' ' } | Group-Object | % { "FAULT x$($_.Count) $($_.Name)" }
Check 'settings button always appears' ($missing -eq 0) "$missing of $Rounds missing"
if ($Stock) { exit 0 }; Get-Content "$Data\shell-1.log" | Select-String 'failed' | Group-Object | % { "$($_.Count) $($_.Name)" }; Get-Content "$Data\host.log" | Select-String 'safe mode'
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
