. ./tests/Common.ps1
$script = @'
Add-Type -AssemblyName System.Windows.Forms
$folder = $args[0]; $forms = @(); $timer = New-Object Windows.Forms.Timer; $timer.Interval = 100
$timer.Add_Tick({ $want = [int](Get-Content "$folder\want.txt"); while ($script:forms.Count -lt $want) { $form = New-Object Windows.Forms.Form; $form.Text = "Window number $($script:forms.Count + 1)"; $form.StartPosition = 'Manual'; $form.Location = New-Object Drawing.Point 1200, 100; $form.Size = New-Object Drawing.Size 300, 200; $form.Show(); $script:forms += $form }; while ($script:forms.Count -gt $want) { $script:forms[-1].Close(); $script:forms = @($script:forms | Select-Object -SkipLast 1) } })
$timer.Start(); [Windows.Forms.Application]::Run()
'@
Set-Content "$Out\crowd-windows.ps1" $script; Set-Content "$Out\want.txt" 0
Add-Type -Name Read0 -Namespace Windows -MemberDefinition '[StructLayout(LayoutKind.Sequential)] public struct A { public int Size, On; } [DllImport("user32.dll")] public static extern bool SystemParametersInfo(int a, int b, ref A c, int d); public static int Turn(int on) { var a = new A { Size = 8, On = on }; SystemParametersInfo(0x49, 8, ref a, 1); return on; }'; [void][Windows.Read0]::Turn(1)
Prepare-Desktop
"install $(App '--install --startup' $Exe)"; Start-Sleep 8; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 1
$info = New-Object Diagnostics.ProcessStartInfo 'pwsh'; $info.CreateNoWindow = $true; $info.UseShellExecute = $false; foreach ($part in '-NoProfile', '-File', "$Out\crowd-windows.ps1", "$Out") { $info.ArgumentList.Add($part) }; $maker = [Diagnostics.Process]::Start($info); Start-Sleep 3
function Windows($count) { foreach ($try in 1..20) { try { [IO.File]::WriteAllText("$Out\want.txt", "$count"); break } catch { Start-Sleep -Milliseconds 50 } }; Start-Sleep -Milliseconds 1600 }
function Crowd($name, $steps) {
	Windows 0; $calm = Blocks; $worst = Clashes $calm; $log = @()
	foreach ($count in $steps) { Windows $count; $now = Blocks; $clash = Clashes $now; if ($clash) { Start-Sleep 1; $now = Blocks; $clash = Clashes $now }; if ($clash) { $log += "$count windows: $clash" }; if ($count -eq 5) { [void](Shot "$name-5") } }
	[void](Shot "$name-full"); if ($log) { Write-Host $now.Raw }; Check "$name never overlaps" (-not $log -and -not $worst) "$worst $($log -join '; ')"
	Windows 0; Start-Sleep 1; $back = Blocks; $moved = foreach ($key in 'clock', 'media', 'monitor', 'start') { if ($calm[$key] -and $back[$key]) { [math]::Abs($calm[$key][0] - $back[$key][0]) } }; if (($moved | Measure-Object -Maximum).Maximum -gt 24) { Write-Host "ROW $name before $($calm.Raw)"; Write-Host "ROW $name after $($back.Raw)"; Start-Sleep 2; Write-Host "ROW $name later $((Blocks).Raw)" }; Check "$name returns" (($moved | Measure-Object -Maximum).Maximum -le 24 -or [math]::Abs($calm.apps[1] - $back.apps[1]) -gt 8) "$($moved -join ' ') apps $($calm.apps[1]) then $($back.apps[1])"
}
Setting 'native.combine' 2; Start-Sleep 3
Setting 'layout.clock' 2; Setting 'layout.clockx' 330; Crowd 'clock' (1, 2, 3, 5, 8, 12)
Setting 'monitor.enabled' 1; Setting 'layout.monitor' 2; Setting 'layout.monitorx' 430; Setting 'layout.clockx' 340; Crowd 'clock-and-monitor' (1, 3, 5, 9, 14)
Setting 'layout.clock' 2; Setting 'layout.clockx' -330; Setting 'layout.start' 1; Setting 'layout.startx' 8; Crowd 'left-side' (1, 3, 5, 9, 14)
Setting 'layout.apps' 1; Setting 'layout.appsx' 300; Setting 'layout.clockx' -100; Crowd 'left-apps' (1, 3, 5, 9)
foreach ($name in 'start', 'apps') { Setting "layout.$name" 0 }; foreach ($zone in 1..4) { Setting 'layout.clockjoin' $zone; Setting 'layout.monitorjoin' $zone; Setting 'layout.clock' 1; Setting 'layout.monitor' 1; Crowd "joined-$zone" (2, 5, 14) }; foreach ($name in 'clockjoin', 'monitorjoin') { Setting "layout.$name" 0 }
foreach ($name in 'clock', 'monitor', 'start', 'apps') { Setting "layout.$name" 0 }; Setting 'clock.position' 1; Crowd 'beside' (1, 3, 5, 9, 14)
Setting 'clock.position' 0; Setting 'monitor.enabled' 0; Setting 'native.windows' 0; Setting 'native.icons' 0; Setting 'native.wallpaper' 0; Start-Sleep 3
Add-Type -Name Read -Namespace Windows -MemberDefinition '[StructLayout(LayoutKind.Sequential)] public struct A { public int Size, On; } [DllImport("user32.dll")] public static extern bool SystemParametersInfo(int a, int b, ref A c, int d); public static int Minimize() { var a = new A { Size = 8 }; SystemParametersInfo(0x48, 8, ref a, 0); return a.On; } [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern System.IntPtr FindWindowEx(System.IntPtr a, System.IntPtr b, string c, string d); [DllImport("user32.dll")] public static extern bool IsWindowVisible(System.IntPtr w); public static bool Icons() { var top = System.IntPtr.Zero; foreach (var name in new[] { "Progman", "WorkerW" }) { top = System.IntPtr.Zero; while ((top = FindWindowEx(System.IntPtr.Zero, top, name, null)) != System.IntPtr.Zero) { var view = FindWindowEx(top, System.IntPtr.Zero, "SHELLDLL_DefView", null); if (view != System.IntPtr.Zero) return IsWindowVisible(FindWindowEx(view, System.IntPtr.Zero, "SysListView32", null)); } } return false; }'
[void](Shot 'icons-hidden'); Check 'window animation turns off' ([Windows.Read]::Minimize() -eq 0); Check 'desktop icons hide' (-not [Windows.Read]::Icons()); Check 'wallpaper fit changes' ((Get-Content "$Base\native.ini" -Raw) -match 'wallpaper=') (Get-Content "$Base\native.ini" -Raw)
[void](App '--off'); Start-Sleep 4; Check 'window animation returns' ([Windows.Read]::Minimize() -ne 0); Check 'desktop icons return' ([Windows.Read]::Icons()); [void](Shot 'off')
Stop-Process $maker -Force -EA SilentlyContinue; Get-Content "$Data\shell-*.log" | Select-String 'failed'; Check 'no crashes logged' (@(Own-Crashes).Count -eq 0)
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
