param([switch]$Stock)
. ./tests/Common.ps1
Prepare-Desktop
if (-not $Stock) { "install $(App '--install --startup' $Exe)"; Start-Sleep 8 }
$began = Get-Date
foreach ($round in 1..13) { Get-Process explorer | Stop-Process -Force; Start-Sleep (6 + $round % 4); Key 0x5B; Start-Sleep 1; Key 0x4E; Start-Sleep -Milliseconds 900; Key 0x1B; Key 0x1B; Start-Sleep -Milliseconds 400 }
$faults = @(Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error'; StartTime = $began } -EA SilentlyContinue)
Write-Host "FAULTS $($faults.Count)"
$faults | % { "FAULT " + ((($_.Message -split "`n") | Select-String 'application name|module name|Exception code|offset') -join ' ') -replace '\s+', ' ' }
$reports = Get-ChildItem 'C:\ProgramData\Microsoft\Windows\WER' -Recurse -Filter Report.wer -EA SilentlyContinue | ? LastWriteTime -gt $began
foreach ($report in $reports) { $text = Get-Content $report.FullName; if ($text -match 'SearchHost|StartMenu|explorer') { "REPORT module loaded: $([bool]($text -match 'style-'))" } }
exit 0
