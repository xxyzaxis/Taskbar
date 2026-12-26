$env:BUILD = 'inside'
& ./tests/arrange.ps1
exit $LASTEXITCODE
