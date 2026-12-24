. ./tests/Common.ps1
Prepare-Desktop
[void](Shot 'before')
"install exit $(Umbra '--install --startup' $Exe)"
Start-Sleep 12
[void](Shot 'after')
Key 0x1B; Start-Sleep 1; Key 0x5B; Start-Sleep 3; [void](Shot 'start')
$tile = Find-Element 'Settings' 'NameProperty'; if ($tile) { $a = $tile.Current.BoundingRectangle; Move-To ([int]($a.X + 40)) ([int]($a.Y + 40)); Start-Sleep 1; [void](Shot 'hover') }
"entry $(Click-Element 'UmbraEntry')"; [void](Shot 'panel0')
foreach ($page in 1..4) { "page $page $(Click-Element "UmbraPage$page")"; [void](Shot "panel$page") }
Setting 'general.dump' 1; Start-Sleep 2
"back $(Click-Element 'UmbraBack')"; [void](Shot 'back')
Key 0x1B; Start-Sleep 1
Key 0x5B; Start-Sleep 2; Click-Element 'PowerButton'; [void](Shot 'power'); Key 0x1B; Start-Sleep 1; Key 0x1B; Start-Sleep 1
Key 0x5B; Start-Sleep 2; Key 0x4E; Start-Sleep -Milliseconds 300; Key 0x4F; Start-Sleep 4; [void](Shot 'search'); Setting 'general.dump' 2; Start-Sleep 2; Key 0x1B; Key 0x1B; Start-Sleep 1
"off $(Umbra '--off')"; Start-Sleep 4; Key 0x5B; Start-Sleep 3; [void](Shot 'off'); Key 0x1B
Copy-Item "$Data\*" $Out
Get-Content "$Data\*.log"
Get-Content "$Data\settings.ini"
Get-Process Umbra, explorer, StartMenuExperienceHost, SearchHost -EA SilentlyContinue | Format-Table Name, Id, WorkingSet64, PrivateMemorySize64, StartTime | Out-String
Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error' } -MaxEvents 5 -EA SilentlyContinue | % Message
exit 0
