$env:BUILD = 'inside'
$env:TELL = "1"
& ./tests/drawn.ps1
exit $LASTEXITCODE
