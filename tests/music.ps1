. ./tests/Common.ps1
$page = "$Out\player.html"
$bytes = New-Object byte[] (8000 * 90 + 44)
$head = [Text.Encoding]::ASCII.GetBytes('RIFF') + [BitConverter]::GetBytes([int](8000 * 90 + 36)) + [Text.Encoding]::ASCII.GetBytes('WAVEfmt ') + [BitConverter]::GetBytes([int]16) + [BitConverter]::GetBytes([int16]1) + [BitConverter]::GetBytes([int16]1) + [BitConverter]::GetBytes([int]8000) + [BitConverter]::GetBytes([int]8000) + [BitConverter]::GetBytes([int16]1) + [BitConverter]::GetBytes([int16]8) + [Text.Encoding]::ASCII.GetBytes('data') + [BitConverter]::GetBytes([int](8000 * 90))
[Array]::Copy($head, $bytes, 44); for ($i = 44; $i -lt $bytes.Length; $i++) { $bytes[$i] = if (($i -shr 4) -band 1) { 134 } else { 122 } }
[IO.File]::WriteAllBytes("$Out\tone.wav", $bytes)
$cover = New-Object Drawing.Bitmap 256, 256; $pen = [Drawing.Graphics]::FromImage($cover); $pen.Clear([Drawing.Color]::FromArgb(230, 90, 60)); $pen.FillEllipse([Drawing.Brushes]::Gold, 60, 60, 136, 136); $cover.Save("$Out\cover.png")
@'
<title>start</title><audio id=a loop autoplay></audio><script>
let a = document.getElementById('a'), n = 1, m = navigator.mediaSession;
function show() { m.metadata = new MediaMetadata({ title: 'Test Song ' + n, artist: 'Sample Artist', album: 'Album', artwork: [{ src: location.origin + '/cover.png', sizes: '256x256', type: 'image/png' }] }); mark(); }
function mark() { document.title = 'song' + n + (a.paused ? ' paused' : ' playing') + ' at' + Math.floor(a.currentTime); }
m.setActionHandler('nexttrack', () => { n++; show(); }); m.setActionHandler('previoustrack', () => { n--; show(); });
m.setActionHandler('play', () => a.play()); m.setActionHandler('pause', () => a.pause()); m.setActionHandler('seekto', d => { a.currentTime = d.seekTime; });
fetch('tone.wav').then(r => r.blob()).then(b => { a.src = URL.createObjectURL(b); a.play(); }); a.onplay = a.onpause = mark; setInterval(mark, 300); show();
</script>
'@ | Set-Content $page
Prepare-Desktop
$web = Start-Process python "-m http.server 8124 --bind 127.0.0.1 --directory `"$Out`"" -PassThru -WindowStyle Hidden; Start-Sleep 2
"install $(App '--install --startup' $Exe)"; Start-Sleep 7
Start-Process msedge "--no-first-run --no-default-browser-check --disable-features=msEdgeWelcomePage --user-data-dir=`"$env:TEMP\edgetest`" --autoplay-policy=no-user-gesture-required --app=http://127.0.0.1:8124/player.html"
function Title { (Get-Process msedge -EA SilentlyContinue | ? MainWindowTitle -match 'song').MainWindowTitle }
$until = (Get-Date).AddSeconds(25); while (-not (Title) -and (Get-Date) -lt $until) { Start-Sleep -Milliseconds 300 }; Start-Sleep 6; "player: $(Title)"
(New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 2; $none = Shot 'off'
Setting 'media.enabled' 1; Setting 'media.place' 1; Start-Sleep 3; $on = Shot 'right'
$wide = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'
$red = @(1250..1800 | ? { $c = $on.GetPixel($_, 1046); $c.R -gt 200 -and $c.G -lt 120 -and $c.B -lt 90 }); Check 'album art shows' ($red.Count -gt 15) "$($red.Count) at $($red[0])"
$x = $red[0]; $button = $x + 260 - 8 - 14
Click ($button - 28) 1056; Start-Sleep 2; Check 'pause works' ((Title) -match 'paused') (Title)
Click ($button - 28) 1056; Start-Sleep 2; Check 'play works' ((Title) -match 'playing') (Title)
Click $button 1056; Start-Sleep 3; Check 'next track works' ((Title) -match 'song2') (Title); [void](Shot 'next')
Click ($x + 90) 1056; Start-Sleep 2; $card = Shot 'card'; Move-To 1000 400
$found = $false; foreach ($cy in 800..1020) { $c = $card.GetPixel($x + 20, $cy); if ($c.R -gt 200 -and $c.G -lt 120 -and $c.B -lt 90) { $found = $true } }; Check 'widget card opens' $found
Click ($x - 4 + 130 + 100) 992; Start-Sleep 2; $at = if ((Title) -match 'at(\d+)') { [int]$Matches[1] }; Check 'seek bar works' ($at -ge 62 -and $at -le 85) "$at s"
Key 0x1B; Start-Sleep 1
Setting 'media.place' 0; Start-Sleep 2; [void](Shot 'left'); Setting 'media.place' 2; Setting 'clock.position' 1; Start-Sleep 2; [void](Shot 'beside'); Setting 'clock.position' 0
Setting 'media.buttons' 0; Setting 'media.width' 160; Start-Sleep 1; [void](Shot 'small'); Setting 'media.buttons' 1; Setting 'media.width' 260
Setting 'layout.clockjoin' 3; Setting 'layout.clock' 1; Setting 'layout.mediajoin' 3; Setting 'layout.mediaturn' 1; Setting 'layout.media' 1
foreach ($align in 1, 0) { Setting 'taskbar.align' $align; Start-Sleep 3; $now = Blocks; $end = $now.apps[0] + $now.apps[1]; [void](Shot "joined-$align"); Check "music sticks after the clock, align $align" ([math]::Abs($now.clock[0] - $end - 8) -le 2 -and [math]::Abs($now.media[0] - $now.clock[0] - $now.clock[1] - 8) -le 2 -and $now.media[1] -gt 200 -and -not (Clashes $now)) $now.Raw }
Setting 'layout.mediajoin' 4; Start-Sleep 2; $now = Blocks; Check 'music sticks to the tray' ([math]::Abs($now.media[0] + $now.media[1] + 8 - $now.tray[0]) -le 2 -and $now.tray[0] + $now.tray[1] -ge 1915 -and -not (Clashes $now)) $now.Raw
foreach ($name in 'clockjoin', 'clock', 'mediajoin', 'mediaturn', 'media') { Setting "layout.$name" 0 }; Setting 'taskbar.align' -1; Start-Sleep 1
Get-Process explorer | Stop-Process -Force; Start-Sleep 12; Key 0x1B; Start-Sleep 1; [void](Shot 'restarted')
Get-Process msedge -EA SilentlyContinue | Stop-Process -Force; Start-Sleep 3; [void](Shot 'stopped')
Setting 'media.enabled' 0; Start-Sleep 1; [void](Shot 'disabled')
Stop-Process $web; Get-Content "$Data\shell-0.log" | Select-String 'failed|unavailable'
$faults = Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error' } -EA SilentlyContinue | ? Message -match 'explorer'
Check 'no crashes logged' (-not $faults) ($faults | % { $_.Message -replace '\s+', ' ' })
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
