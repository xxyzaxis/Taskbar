param([string]$Ids = '')
. ./tests/Common.ps1
if (-not $Ids) { python -I tests/probe.py 2>&1 | % { Write-Host "P $_" }; exit 0 }
Prepare-Desktop
python -I tests/feature.py ($Ids -split '_') 2>&1 | % { Write-Host "P $_" }
Get-Process explorer | Stop-Process -Force; Start-Sleep 12
[void](Shot 'stock')
"install $(App '--install --startup' $Exe)"; Start-Sleep 8
Setting 'clock.position' 1; Start-Sleep 3; Setting 'general.dump' 5; Start-Sleep 1; [void](Shot 'beside')
Get-Content "$Data\shell-0.log" | Select-Object -Last 4 | % { Write-Host "P $_" }
Get-Process explorer | % { $_.Modules } | ? ModuleName -match 'Taskbar.View|SystemTray' | % { Write-Host "P module $($_.FileName) $($_.FileVersionInfo.FileVersion)" }
exit 0
