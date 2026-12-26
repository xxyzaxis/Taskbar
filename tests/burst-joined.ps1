$env:BUILD = 'inside'
$env:JOIN = '1'
& ./tests/burst.ps1
exit $LASTEXITCODE
