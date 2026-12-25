$env:BUILD = 'before'
& ./tests/center.ps1
$code = $LASTEXITCODE; $Data = "$env:LOCALAPPDATA\Programs\TaskbarStart\data"; Get-Content "$Data\shell-0.log" | Select-String "slot|tray moved" | Select-Object -First 9 | % { Write-Host "L $_" }; Get-Content "$Data\layout.txt" -EA SilentlyContinue | % { Write-Host "R $_" }
exit $code
