. ./tests/Common.ps1
$script:Turn = 900; function Prof($name) { $script:Turn++; Setting 'general.dump' $script:Turn; Start-Sleep -Milliseconds 300; Write-Host "LAG $name $((Get-Content "$Data\shell-0.log" | Select-String PROF | Select-Object -Last 1).Line)" }
Prepare-Desktop; "install $(App '--install --startup' $Exe)"; Start-Sleep 9
function Phase($name) { Start-Sleep 3; Prof 'reset'; Start-Sleep 5; Prof "$name idle 5s"; foreach ($i in 1..5) { Key 0x5B; Start-Sleep 1; Key 0x5B; Start-Sleep 1 }; Prof "$name 5x start"; $id = (Get-Process explorer | Sort-Object WorkingSet64 | Select-Object -Last 1).Id; $c = (Get-Process -Id $id).TotalProcessorTime.TotalMilliseconds; Start-Sleep 5; Write-Host "LAG $name explorer idle cpu $((Get-Process -Id $id).TotalProcessorTime.TotalMilliseconds - $c) ms in 5s" }
Phase 'default'; Setting 'clock.position' 1; Phase 'clock'; Setting 'media.enabled' 1; Setting 'monitor.enabled' 1; Setting 'island.style' 1; Phase 'all'; Setting 'layout.start' 1; Setting 'layout.startx' 8; Phase 'arranged'
exit 0
