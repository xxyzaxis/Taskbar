. ./tests/Common.ps1
Add-Type -AssemblyName UIAutomationClient, UIAutomationTypes
function Places {
	$root = [Windows.Automation.AutomationElement]::RootElement; $by = [Windows.Automation.AutomationElement]
	$list = $null
	foreach ($name in 'Progman', 'WorkerW') { foreach ($top in $root.FindAll('Children', (New-Object Windows.Automation.PropertyCondition ($by::ClassNameProperty), $name))) { $found = $top.FindFirst('Descendants', (New-Object Windows.Automation.PropertyCondition ($by::ClassNameProperty), 'SysListView32')); if ($found) { $list = $found } } }
	$map = @{}; if ($list) { foreach ($item in $list.FindAll('Children', [Windows.Automation.Condition]::TrueCondition)) { $area = $item.Current.BoundingRectangle; if ($item.Current.Name) { $map[$item.Current.Name] = @([int]$area.X, [int]$area.Y, [int]$area.Width, [int]$area.Height) } } }
	$map
}
function Differ($a, $b) { $n = 0; for ($x = 100; $x -lt 1820; $x += 12) { for ($y = 60; $y -lt 1000; $y += 12) { if ([math]::Abs($a.GetPixel($x, $y).G - $b.GetPixel($x, $y).G) -gt 20) { $n++ } } }; $n }
function Moved($a, $b) { $far = 0; foreach ($key in $a.Keys) { if (-not $b[$key] -or [math]::Abs($a[$key][0] - $b[$key][0]) -gt 2 -or [math]::Abs($a[$key][1] - $b[$key][1]) -gt 2) { $far++; Write-Host "moved $key from $($a[$key]) to $($b[$key])" } }; $far }
function Overlaps($map) { $list = @($map.Values); $n = 0; for ($i = 0; $i -lt $list.Count; $i++) { for ($j = $i + 1; $j -lt $list.Count; $j++) { if ([math]::Abs($list[$i][0] + $list[$i][2] / 2 - $list[$j][0] - $list[$j][2] / 2) -lt 60 -and [math]::Abs($list[$i][1] - $list[$j][1]) -lt 60) { $n++ } } }; $n }
function Scene { Get-CimInstance Win32_Process -Filter "Name='TaskbarStart.exe'" | ? CommandLine -match '--desktop ' }
function Spare { (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep -Milliseconds 700; Click 1000 14; Start-Sleep -Milliseconds 200; Move-To 1900 14 }
function Spins($name) { foreach ($try in 1..5) { $one = Shot $name; Start-Sleep -Milliseconds 800; $two = Shot ''; $n = Differ $one $two; if ($n -gt 60 -or (Foreground) -eq 'explorer') { break }; Write-Host "$name retried, $(Foreground) had focus"; Spare; Start-Sleep 5 }; $n }
$desk = [Environment]::GetFolderPath('Desktop'); $maker = New-Object -ComObject WScript.Shell
$programs = 'notepad', 'charmap', 'calc', 'mspaint', 'regedit', 'taskmgr', 'perfmon', 'cmd', 'write', 'control', 'eventvwr', 'msinfo32', 'cleanmgr', 'resmon'
foreach ($name in $programs) { $path = "$env:SystemRoot\System32\$name.exe"; if (-not (Test-Path $path)) { $path = "$env:SystemRoot\$name.exe" }; if (Test-Path $path) { $link = $maker.CreateShortcut("$desk\Test $name.lnk"); $link.TargetPath = $path; $link.Save() } }
Prepare-Desktop
"install $(App '--install --startup' $Exe)"; Start-Sleep 7; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 2; Spare; Start-Sleep 1
$first = Places; "icons $($first.Count)"; [void](Shot 'before')
$codec = [Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | ? MimeType -eq 'image/jpeg'; $quality = New-Object Drawing.Imaging.EncoderParameters 1; $quality.Param[0] = New-Object Drawing.Imaging.EncoderParameter ([Drawing.Imaging.Encoder]::Quality, [long]85)
foreach ($pair in @(1, 'planet'), @(2, 'saturn')) {
	Setting 'desktop.style' $pair[0]; Start-Sleep 4; Spare; Start-Sleep 5; $clock = [Diagnostics.Stopwatch]::StartNew(); $n = 0
	while ($clock.ElapsedMilliseconds -lt 6000) { $image = New-Object Drawing.Bitmap 1920, 1080; $pen = [Drawing.Graphics]::FromImage($image); $pen.CopyFromScreen(0, 0, 0, 0, $image.Size); $small = New-Object Drawing.Bitmap $image, 960, 540; $small.Save("$Out\$($pair[1])-$('{0:d4}' -f [int]$clock.ElapsedMilliseconds).jpg", $codec, $quality); $pen.Dispose(); $image.Dispose(); $small.Dispose(); $n++ }; "$($pair[1]) frames $n"
}
exit 0
