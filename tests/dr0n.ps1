$env:BUILD = 'k0'
$env:LOOSE = '1'
& ./tests/drawn.ps1
exit $LASTEXITCODE
