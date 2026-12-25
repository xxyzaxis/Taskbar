$env:BUILD = 'inside'
& ./tests/features.ps1
exit $LASTEXITCODE
