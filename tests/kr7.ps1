$env:BUILD = 'inside'
& ./tests/drawn.ps1
exit $LASTEXITCODE
