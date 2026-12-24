. ./tests/Common.ps1
Prepare-Desktop
"install $(App '--install --startup' $Exe)"; Start-Sleep 7; Click 1000 500; Start-Sleep 2
Setting 'clock.position' 1; Start-Sleep 4; [void](Shot 'a'); Add-Content "$Data\shell-0.log" '--- shot a'; Start-Sleep 3; [void](Shot 'b')
Get-Content "$Data\shell-0.log"
exit 0
