$env:BUILD = 'inside'
& ./tests/crowd.ps1
exit $LASTEXITCODE
