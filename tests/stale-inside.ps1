$env:BUILD = 'inside'
& ./tests/stale.ps1
exit $LASTEXITCODE
