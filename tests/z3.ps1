$env:JOIN = '1'
$env:ALIGN = '1'
$env:TURNS = '340'
& ./tests/drawn.ps1
exit $LASTEXITCODE
