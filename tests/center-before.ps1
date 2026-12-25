$env:BUILD = 'before'
& ./tests/center.ps1
exit $LASTEXITCODE
