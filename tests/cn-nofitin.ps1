$env:BUILD = 'nofitin'
& ./tests/center.ps1
exit $LASTEXITCODE
