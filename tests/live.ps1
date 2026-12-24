param([string]$Version)
. ./tests/Common.ps1
$arch = if ($env:PROCESSOR_ARCHITECTURE -eq 'ARM64') { 'arm64' } else { 'x64' }
$key = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\TaskbarStart'
Prepare-Desktop
Check 'old version installs' ((App '--install --startup' "$PWD\dist\live\Setup-$arch.exe") -eq 0); Start-Sleep 6
$until = (Get-Date).AddMinutes(8); $count = 0
do {
	$count++; Setting 'update.check' $count; Start-Sleep 12
	$state = Get-Content "$Data\update.ini" -Raw
} while ($state -notmatch "status=available\s+version=$([regex]::Escape($Version))" -and (Get-Date) -lt $until)
Check 'GitHub offers the new version' ($state -match [regex]::Escape($Version)) $state
Setting 'update.install' 1
$until = (Get-Date).AddSeconds(60); while ((Get-ItemProperty $key).DisplayVersion -ne $Version -and (Get-Date) -lt $until) { Start-Sleep 1 }
Check 'update from GitHub installs' ((Get-ItemProperty $key).DisplayVersion -eq $Version) (Get-ItemProperty $key).DisplayVersion
Start-Sleep 8; Check 'module loaded' (Get-Process explorer | % { $_.Modules } | ? ModuleName -like 'style-*')
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
