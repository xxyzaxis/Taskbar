$env:BUILD = 'inside'
$env:TURNS = '150'
& ./tests/drawn.ps1
exit $LASTEXITCODE
