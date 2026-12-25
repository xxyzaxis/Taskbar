param([switch]$Stock, [switch]$Power)
. ./tests/Common.ps1
Prepare-Desktop
if (-not $Stock) { "install $(App '--install --startup' $Exe)"; Start-Sleep 9 }
Click 200 900; Start-Sleep 2; Key 0x5B; Start-Sleep 2; Click 1304 987; Start-Sleep 1
if ($Power) { Move-To 1300 905; Start-Sleep 1; Write-Host "CLICKING SHUT DOWN $(Get-Date -Format HH:mm:ss)"; Click 1300 911 }
else { Move-To 1300 876; Start-Sleep 1; Click 1300 880 }
foreach ($wait in 1..25) { Start-Sleep 1; Write-Host "ALIVE $wait logon $(@(Get-Process LogonUI, LockApp -EA SilentlyContinue).Name)" }
exit 0
