$env:BUILD = 'inside'
$env:TURNS = "220"
& ./tests/drawn.ps1
exit $LASTEXITCODE
