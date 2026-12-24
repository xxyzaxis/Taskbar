. ./tests/Common.ps1
Prepare-Desktop
"install $(App '--install --startup' $Exe)"; Start-Sleep 9; Click 200 900; Start-Sleep 2
Setting 'open.style' 0
foreach ($i in 1..5) { Add-Content "$Data\shell-1.log" "--- open $i"; Key 0x5B; Start-Sleep 2; Key 0x1B; Start-Sleep 1 }
Get-Content "$Data\shell-1.log"
exit 0
