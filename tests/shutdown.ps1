param([switch]$Stock)
. ./tests/Common.ps1
$wide = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'
$power, $item = if ($wide) { @(1304, 987), @(1305, 911) } else { @(1206, 985), @(1200, 911) }
$signal = "$Out\signal.txt"
Prepare-Desktop
if (-not $Stock) { "install $(App '--install --startup' $Exe)"; Start-Sleep 9 }
Start-Process pwsh "-NoProfile -File `"$PWD\tests\guard.ps1`" -Signal `"$signal`"" -RedirectStandardError "$Out\guard-error.txt" -WindowStyle Hidden; Start-Sleep 7; "guard $(Get-Content $signal -EA SilentlyContinue) $(Get-Content "$Out\guard-error.txt")"
Key 0x1B; Click 200 900; Start-Sleep 1; Key 0x5B; Start-Sleep 2; Click $power[0] $power[1]; Start-Sleep 1; Move-To $item[0] $item[1]; Start-Sleep 1; [void](Shot 'before-click'); Click $item[0] $item[1]
foreach ($wait in 1..12) { Start-Sleep 1; if ((Get-Content $signal) -match 'requested') { break } }
$got = Get-Content $signal; shutdown.exe /a 2>$null; [void](Shot 'after-click')
Check 'Shut down starts a shutdown' ($got -match 'requested') $got
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
