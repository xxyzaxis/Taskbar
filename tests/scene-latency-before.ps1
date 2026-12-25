$env:BUILD = 'before'
& ./tests/scene-latency.ps1
exit $LASTEXITCODE
