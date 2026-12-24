. ./tests/Common.ps1
Prepare-Desktop
[void](Shot 'before'); Key 0x5B; Start-Sleep 4; [void](Shot 'before-start'); Key 0x1B; Start-Sleep 1
"install exit $(Umbra "--install --startup" $Exe)"
Start-Sleep 12
[void](Shot 'after')
Key 0x5B; Start-Sleep 4; [void](Shot 'after-start')
Setting 'general.dump' 1; Start-Sleep 3
Key 0x1B; Start-Sleep 1
Get-ChildItem -Recurse $Base | Select FullName, Length | Format-Table -AutoSize | Out-String -Width 200
Copy-Item "$Data\*" $Out
Get-Content "$Data\*.log"
icacls $Data
Get-Process Umbra, explorer, StartMenuExperienceHost, SearchHost -EA SilentlyContinue | Format-Table Name, Id, WorkingSet64, PrivateMemorySize64, StartTime | Out-String
Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error' } -MaxEvents 5 -EA SilentlyContinue | % Message
exit 0
