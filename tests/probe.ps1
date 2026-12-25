(Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion') | Select-Object DisplayVersion, CurrentBuild, UBR | Format-List | Out-String | Write-Host
python -I tests/probe.py 2>&1 | % { Write-Host "P $_" }
exit 0
