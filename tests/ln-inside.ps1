$env:BUILD = 'inside'
& ./tests/long.ps1
exit $LASTEXITCODE
