$env:BUILD = 'k2'
$env:LOOSE = '1'
& ./tests/drawn.ps1
exit $LASTEXITCODE
