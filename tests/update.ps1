. ./tests/Common.ps1
$arch = if ($env:PROCESSOR_ARCHITECTURE -eq 'ARM64') { 'arm64' } else { 'x64' }
$wide = $arch -eq 'arm64'
$left, $top = if ($wide) { 543, 154 } else { 639, 294 }
$gear = if ($wide) { 1260, 987 } else { 1162, 985 }
$site = "$PWD\dist\site"
$latest = ((Get-Content "$site\manifest.ini") -match '^version=')[0].Substring(8)
$key = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\TaskbarStart'
function State { ((Get-Content "$Data\update.ini" -EA SilentlyContinue) -match '^status=') -replace 'status=' }
function Wait-State($wanted, $seconds = 25) { $until = (Get-Date).AddSeconds($seconds); while ((State) -ne $wanted -and (Get-Date) -lt $until) { Start-Sleep -Milliseconds 300 }; State }
function Serve { $script:Server = Start-Process python "-m http.server 8123 --bind 127.0.0.1 --directory `"$site`"" -PassThru -RedirectStandardError "$Out\server$(Get-Random).log" -WindowStyle Hidden; foreach ($try in 1..60) { try { [void](Invoke-WebRequest 'http://127.0.0.1:8123/manifest.ini' -TimeoutSec 2); break } catch { Start-Sleep -Milliseconds 500 } } }
function Requests { Get-Content "$Out\server*.log" -EA SilentlyContinue }
function Bump($name) { $value = [int]((((Get-Content $Ini) -match "^update.$name=")[0]) -replace '.*='); Setting "update.$name" ($value + 1) }
Prepare-Desktop
$original = Get-Content "$site\manifest.ini" -Raw
Check 'old version installs' ((App '--install --startup' "$PWD\dist\test\Setup-$arch.exe") -eq 0); Start-Sleep 7; Click 1000 500; Start-Sleep 3
Setting 'update.auto' 0
Check 'old version recorded' ((Get-ItemProperty $key).DisplayVersion -eq '0.0.1')
Bump check; Check 'offline check fails safely' ((Wait-State 'failed') -eq 'failed') (State)
Serve
Setting 'clock.spacing' 35
Bump check; Check 'update is found' ((Wait-State 'available') -eq 'available') (State)
Check 'nothing downloads by itself' (-not ((Requests) -match '\.exe'))
Key 0x5B; Start-Sleep 3; [void](Shot 'update-icon'); Click ($gear[0] - 44) $gear[1]; Start-Sleep 2; [void](Shot 'update-page'); Key 0x1B; Start-Sleep 1
($original -replace 'sha256=....', 'sha256=0000') | Set-Content "$site\manifest.ini" -NoNewline; Copy-Item "$site\manifest.ini" "$Base\manifest.ini" -Force
Bump install; Check 'tampered download is rejected' ((Wait-State 'failed' 40) -eq 'failed') (State)
Check 'version unchanged after rejection' ((Get-ItemProperty $key).DisplayVersion -eq '0.0.1')
$original | Set-Content "$site\manifest.ini" -NoNewline; Remove-Item "$Base\manifest.ini"
Bump check; [void](Wait-State 'available')
if ($wide) { Key 0x5B; Start-Sleep 2; Click ($gear[0] - 44) $gear[1]; Start-Sleep 2; $ask = Find-Element 'Update to 0.3.0' 'NameProperty'; if (-not $ask) { $ask = Find-Element "Update to $latest" 'NameProperty' }; if ($ask) { $ask.GetCurrentPattern([Windows.Automation.InvokePattern]::Pattern).Invoke() }; [void](Shot 'update-click') } else { Key 0x5B; Start-Sleep 2; Click ($gear[0] - 44) $gear[1]; Start-Sleep 2; $ask = Find-Element 'Update to 0.3.0' 'NameProperty'; if (-not $ask) { $ask = Find-Element "Update to $latest" 'NameProperty' }; if ($ask) { $ask.GetCurrentPattern([Windows.Automation.InvokePattern]::Pattern).Invoke() }; [void](Shot 'update-click') }
$until = (Get-Date).AddSeconds(45); while ((Get-ItemProperty $key).DisplayVersion -ne $latest -and (Get-Date) -lt $until) { Start-Sleep -Milliseconds 500 }
Check 'clicking installs the update' ((Get-ItemProperty $key).DisplayVersion -eq $latest) (Get-ItemProperty $key).DisplayVersion
Start-Sleep 12; Key 0x1B; Start-Sleep 1; [void](Shot 'updated')
Check 'settings kept' ((Get-Content $Ini) -contains 'clock.spacing=35')
Check 'startup kept' ((Get-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run').TaskbarStart)
Check 'one module loaded' (@(Get-Process explorer | % { $_.Modules } | ? ModuleName -like 'style-*').Count -eq 1)
Check 'background runs' (@(Get-Process TaskbarStart).Count -eq 1)
Check 'installed file is the published one' ((Get-FileHash "$Base\TaskbarStart.exe").Hash -eq (Get-FileHash "$site\$latest\Setup-$arch.exe").Hash)
'--- busy'; [void](App '--install --startup' "$PWD\dist\test\Setup-$arch.exe"); Start-Sleep 8; Bump check; [void](Wait-State 'available'); $text = (Get-Content $Ini -Raw) -replace 'update.check=\d+', 'update.check=900'; [IO.File]::WriteAllText($Ini, $text); Start-Sleep -Milliseconds 60; $text = $text -replace 'update.install=\d+', 'update.install=900'; [IO.File]::WriteAllText($Ini, $text)
$until = (Get-Date).AddSeconds(45); while ((Get-ItemProperty $key).DisplayVersion -ne $latest -and (Get-Date) -lt $until) { Start-Sleep -Milliseconds 500 }
Check 'update click during a check is not lost' ((Get-ItemProperty $key).DisplayVersion -eq $latest) (Get-ItemProperty $key).DisplayVersion; Start-Sleep 8
[void](App '--uninstall --silent'); $until = (Get-Date).AddSeconds(25); while ((Test-Path $Base) -and (Get-Date) -lt $until) { Start-Sleep -Milliseconds 500 }; Start-Sleep 4
$setup = Start-Process "$PWD\dist\test\Setup-$arch.exe" -PassThru; Start-Sleep 4; [void](Shot 'setup'); (New-Object -ComObject WScript.Shell).AppActivate($setup.Id) | Out-Null; Key 0x0D
$until = (Get-Date).AddSeconds(45); while ((Get-ItemProperty $key -EA SilentlyContinue).DisplayVersion -ne $latest -and (Get-Date) -lt $until) { Start-Sleep -Milliseconds 500 }
Check 'old setup file installs the newest version' ((Get-ItemProperty $key -EA SilentlyContinue).DisplayVersion -eq $latest)
Start-Sleep 6; $setup = Start-Process "$PWD\dist\test\Setup-$arch.exe" -PassThru; Start-Sleep 5; [void](Shot 'launcher'); $setup.CloseMainWindow() | Out-Null; Start-Sleep 1
if (-not $setup.HasExited) { $setup.Kill() }
Check 'launcher keeps the newest version' ((Get-ItemProperty $key).DisplayVersion -eq $latest)
Stop-Process $Server -Force
Get-Content "$Data\host.log"; Requests
Write-Host "$(@($script:Results | ? Pass).Count) of $($script:Results.Count) passed"
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
