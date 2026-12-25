$env:BUILD = 'before'
& ./tests/music.ps1
exit $LASTEXITCODE
