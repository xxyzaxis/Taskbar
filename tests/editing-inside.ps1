$env:BUILD = 'inside'
& ./tests/editing.ps1
exit $LASTEXITCODE
