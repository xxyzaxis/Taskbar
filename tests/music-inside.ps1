$env:BUILD = 'inside'
& ./tests/music.ps1
exit $LASTEXITCODE
