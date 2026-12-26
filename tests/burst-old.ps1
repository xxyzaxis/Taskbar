$env:BUILD = 'old'
& ./tests/burst.ps1
exit $LASTEXITCODE
