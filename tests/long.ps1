. ./tests/Common.ps1
Prepare-Desktop
"install $(App '--install' $Exe)"; Start-Sleep 8; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 1; Click 1000 500
Setting 'clock.position' 1; Start-Sleep 3
function Inked($image) { $box = (Blocks).clock; $count = 0; for ($x = $box[0]; $x -lt $box[0] + $box[1]; $x++) { for ($y = 1036; $y -lt 1078; $y++) { $c = $image.GetPixel($x, $y); if ($c.R -gt 190 -and $c.G -gt 190 -and $c.B -gt 190) { $count++ } } }; $count }
$n = 0; foreach ($format in 'dddd, d MMMM yyyy', 'd MMMM yyyy', 'dddd, d MMMM yyyy', 'yyyy-MM-dd', 'ddd, d MMM yyyy', 'dddd, d MMMM yyyy') { $n++; Setting 'clock.dateformat' $format; Start-Sleep -Milliseconds 1500; $ink = Inked (Shot "long-$n"); Check "clock drawn $n $format" ($ink -gt 60) $ink }
foreach ($size in 18, 12, 20) { $n++; Setting 'clock.timesize' $size; Start-Sleep -Milliseconds 1500; $ink = Inked (Shot "long-$n"); Check "clock drawn $n size $size" ($ink -gt 60) $ink }
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
