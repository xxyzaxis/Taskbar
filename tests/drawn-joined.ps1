$env:JOIN = '1'
$env:ALIGN = '0'
$env:TURNS = '150'
& ./tests/drawn.ps1
exit $LASTEXITCODE
