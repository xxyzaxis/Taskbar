. ./tests/Common.ps1
Prepare-Desktop
"install $(App '--install --startup' $Exe)"; Start-Sleep 9; Click 200 900; Start-Sleep 2
Setting 'open.style' 0; Key 0x5B; Start-Sleep 2; Key 0x1B; Start-Sleep 2; Add-Content "$Data\shell-1.log" '--- second'; Key 0x5B; Start-Sleep 2; Key 0x1B; Start-Sleep 1
Setting 'open.place' 1; Add-Content "$Data\shell-1.log" '--- middle'; Key 0x5B; Start-Sleep 2; [void](Shot 'middle'); Setting 'general.dump' 1; Start-Sleep 1; "front $(Foreground)"; Key 0x1B
Get-Content "$Data\shell-1.log"; Copy-Item "$Data\tree-1*" $Out
exit 0
