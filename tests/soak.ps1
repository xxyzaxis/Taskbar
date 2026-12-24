. ./tests/Common.ps1
Prepare-Desktop
Key 0x1B; Click 1000 500; Start-Sleep 2
function Private-Memory($name) { [math]::Round((Get-Process $name -EA SilentlyContinue | Measure-Object PrivateMemorySize64 -Sum).Sum / 1MB, 1) }
function Cycle($label) {
	foreach ($block in 1..2) {
		foreach ($round in 1..50) { Key 0x5B; Start-Sleep -Milliseconds 280 }
		Start-Sleep 3
		Write-Host ("{0} after {1} opens: Start {2} MB, explorer {3} MB, search {4} MB" -f $label, ($block * 25), (Private-Memory StartMenuExperienceHost), (Private-Memory explorer), (Private-Memory SearchHost))
	}
	Key 0x1B; Start-Sleep 1
}
Cycle 'stock'
$old = "$PWD\dist\old\Umbra-$(if ($env:PROCESSOR_ARCHITECTURE -eq 'ARM64') { 'arm64' } else { 'x64' }).exe"
$oldBase = "$env:LOCALAPPDATA\Programs\Umbra"
$mode = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize'
$native = (Get-ItemProperty $mode).SystemUsesLightTheme
if (Test-Path $old) {
	Check 'install previous build' ((App '--install --startup' $old) -eq 0); Start-Sleep 8; Click 1000 500; Start-Sleep 3
	$text = (Get-Content "$oldBase\data\settings.ini" -Raw) -replace 'clock.spacing=\d+', 'clock.spacing=40'
	[IO.File]::WriteAllText("$oldBase\data\settings.ini", $text); Start-Sleep 1
	$process = Start-Process $Exe '--install --startup' -PassThru; $null = $process.Handle; [void]$process.WaitForExit(90000)
	Check 'upgrade from the previous build' ($process.ExitCode -eq 0) $process.ExitCode; Start-Sleep 10
	Check 'previous build removed' (-not (Test-Path $oldBase) -and -not (Get-Process Umbra -EA SilentlyContinue))
	$loaded = @(Get-Process explorer | % { $_.Modules } | ? { $_.ModuleName -like 'umbra-*' -or $_.ModuleName -like 'style-*' })
	Check 'one module after upgrade' ($loaded.Count -eq 1) ($loaded | % ModuleName)
	Check 'settings kept after upgrade' ((Get-Content $Ini) -contains 'clock.spacing=40')
	Check 'original theme remembered' ((Get-Content "$Base\native.ini") -contains "mode=$native,0") (Get-Content "$Base\native.ini")
	Setting 'clock.spacing' 15; [void](Shot 'upgraded')
	Check 'upgrade over a running copy' ((App '--install --startup' $Exe) -eq 0); Start-Sleep 6
} else { "install $(App '--install --startup' $Exe)"; Start-Sleep 8 }
Get-Process StartMenuExperienceHost, SearchHost -EA SilentlyContinue | Stop-Process -Force; Start-Sleep 6
Cycle 'styled'
Setting 'general.dump' 3; Start-Sleep 2; Get-Content "$Data\*.log" | Select-String 'tracked|failed'
$faults = Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error' } -EA SilentlyContinue | ? Message -match 'explorer|StartMenu|SearchHost|TaskbarStart'
Check 'no crashes logged' (-not $faults) ($faults | % { ($_.Message -split "`n")[0..3] -join ' ' })
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
