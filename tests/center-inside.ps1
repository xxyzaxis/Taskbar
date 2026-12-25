$env:BUILD = 'inside'
& ./tests/center.ps1
exit $LASTEXITCODE
