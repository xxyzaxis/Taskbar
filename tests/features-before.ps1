$env:BUILD = 'before'
& ./tests/features.ps1
exit $LASTEXITCODE
