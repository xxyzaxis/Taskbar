. ./tests/Common.ps1
Prepare-Desktop
Key 0x1B; Click 1000 500; Start-Sleep 2
function Private-Memory($name) { [math]::Round((Get-Process $name -EA SilentlyContinue | Measure-Object PrivateMemorySize64 -Sum).Sum / 1MB, 1) }
function Cycle($label) {
	foreach ($block in 1..4) {
		foreach ($round in 1..50) { Key 0x5B; Start-Sleep -Milliseconds 280 }
		Start-Sleep 3
		Write-Host ("{0} after {1} opens: Start {2} MB, explorer {3} MB, search {4} MB" -f $label, ($block * 25), (Private-Memory StartMenuExperienceHost), (Private-Memory explorer), (Private-Memory SearchHost))
	}
	Key 0x1B; Start-Sleep 1
}
Cycle 'stock'
$old = Join-Path $PWD "dist\old\$(Split-Path $Exe -Leaf)"
if (Test-Path $old) {
	Check 'install previous build' ((Umbra '--install --startup' $old) -eq 0); Start-Sleep 8; Click 1000 500; Start-Sleep 3
	$before = (Get-ChildItem "$Base\shell\*.dll").Name
	Setting 'clock.spacing' 40
	Check 'upgrade over a running copy' ((Umbra '--install --startup' $Exe) -eq 0); Start-Sleep 12
	$loaded = @(Get-Process explorer | % { $_.Modules } | ? ModuleName -like 'umbra-*')
	Check 'one module after upgrade' ($loaded.Count -eq 1 -and $loaded[0].ModuleName -ne $before) ($loaded | % ModuleName)
	Check 'settings kept after upgrade' ((Get-Content $Ini) -contains 'clock.spacing=40')
	Setting 'clock.spacing' 15; [void](Shot 'upgraded')
} else { "install $(Umbra '--install --startup' $Exe)"; Start-Sleep 8 }
Get-Process StartMenuExperienceHost, SearchHost -EA SilentlyContinue | Stop-Process -Force; Start-Sleep 6
Cycle 'umbra'
Setting 'general.dump' 3; Start-Sleep 2; Get-Content "$Data\*.log" | Select-String 'tracked|failed'
$faults = Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error' } -EA SilentlyContinue | ? Message -match 'explorer|StartMenu|SearchHost|Umbra'
Check 'no crashes logged' (-not $faults) ($faults | % { ($_.Message -split "`n")[0..3] -join ' ' })
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
