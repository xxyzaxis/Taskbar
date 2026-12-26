$env:BUILD = 'inside'
& ./tests/burst.ps1
exit $LASTEXITCODE
