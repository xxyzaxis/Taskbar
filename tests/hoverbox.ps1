. ./tests/Common.ps1
Prepare-Desktop
"install $(App '--install' $Exe)"; Start-Sleep 8; Setting 'clock.position' 1; Start-Sleep 3; Setting 'general.dump' 55; Start-Sleep 2
$lines = Get-ChildItem "$Data\tree-0*.txt" | % { Get-Content $_ }; $at = ($lines | Select-String 'OmniButton#NotificationCenterButton' | Select-Object -First 1).LineNumber
$lines[($at - 2)..($at + 60)] | % { Write-Host "TREE $_" }
exit 0
