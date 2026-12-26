$env:BUILD = 'kt'
$env:JOIN = '1'
$env:ALIGN = '1'
$env:TURNS = '170'
& ./tests/drawn.ps1
exit $LASTEXITCODE
