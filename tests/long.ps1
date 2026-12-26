. ./tests/Common.ps1
Prepare-Desktop
"install $(App '--install' $Exe)"; Start-Sleep 8; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 1; Click 1000 500
Setting 'clock.position' 1; Start-Sleep 3
$n = 0; foreach ($format in 'dddd, d MMMM yyyy', 'd MMMM yyyy', 'dddd, d MMMM yyyy') { foreach ($wait in 2, 5) {
	$n++; Setting 'clock.dateformat' $format; Start-Sleep $wait; [void](Shot "long-$n"); Setting 'general.dump' (300 + $n); Start-Sleep 1
	Write-Host "ROW $n $format $((Get-Content "$Data\shell-0.log" | Select-String 'actual icons' | Select-Object -Last 1).Line)"
	Get-ChildItem "$Data\tree-0*.txt" | % { Get-Content $_ } | Select-String 'OmniButton#NotificationCenterButton' -Context 9, 18 | % { ($_.Context.PreContext + $_.Line + $_.Context.PostContext) | % { Write-Host "ROW $n | $_" } }
} }
exit 0
