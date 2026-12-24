. ./tests/Common.ps1
Prepare-Desktop
"install exit $(Umbra '--install --startup' $Exe)"
Start-Sleep 6; Key 0x1B; Start-Sleep 1
Setting 'general.dump' 1; Start-Sleep 2; [void](Shot 'one')
Copy-Item "$Data\*" $Out
Get-Process explorer | Stop-Process -Force; Start-Sleep 12
[void](Shot 'two'); Key 0x5B; Start-Sleep 3; [void](Shot 'three')
Get-ChildItem C:\Windows\Fonts\bahn* | Select Name; Get-Content "$Data\*.log"
exit 0
