. ./tests/Common.ps1
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type -Name Flash -Namespace Win -MemberDefinition '[StructLayout(LayoutKind.Sequential)] public struct Info { public uint Size; public IntPtr Window; public uint Flags; public uint Count; public uint Timeout; } [DllImport("user32.dll")] public static extern bool FlashWindowEx(ref Info info); public static void Go(IntPtr window) { var info = new Info(); info.Size = (uint)Marshal.SizeOf(typeof(Info)); info.Window = window; info.Flags = 2; info.Count = 7; FlashWindowEx(ref info); }'
$script = @'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -Name Flash -Namespace Win -MemberDefinition '[StructLayout(LayoutKind.Sequential)] public struct Info { public uint Size; public IntPtr Window; public uint Flags; public uint Count; public uint Timeout; } [DllImport("user32.dll")] public static extern bool FlashWindowEx(ref Info info); public static void Go(IntPtr window) { var info = new Info(); info.Size = (uint)Marshal.SizeOf(typeof(Info)); info.Window = window; info.Flags = 2; info.Count = 7; FlashWindowEx(ref info); }'
$folder = $args[0]; $script:forms = @(); $timer = New-Object Windows.Forms.Timer; $timer.Interval = 30
$timer.Add_Tick({ $want = @(Get-ChildItem $folder -Name).Count; while ($script:forms.Count -lt $want) { $form = New-Object Windows.Forms.Form; $form.Text = "Window $($script:forms.Count + 1)"; $form.WindowState = 'Minimized'; $form.Show(); $script:forms += $form; [Win.Flash]::Go($form.Handle) }; while ($script:forms.Count -gt $want) { $script:forms[-1].Close(); $script:forms = @($script:forms | Select-Object -SkipLast 1) } })
$timer.Start(); [Windows.Forms.Application]::Run()
'@
Set-Content "$Out\flash-windows.ps1" $script; $wins = "$env:TEMP\wins"; [void](New-Item -ItemType Directory $wins -Force)
Prepare-Desktop
Add-Type -Name Paper -Namespace Wall -MemberDefinition '[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern bool SystemParametersInfo(int a, int b, string c, int d);'
$black = New-Object Drawing.Bitmap 64, 64; $black.Save("$Out\black.bmp", [Drawing.Imaging.ImageFormat]::Bmp); [void][Wall.Paper]::SystemParametersInfo(20, 0, (Resolve-Path "$Out\black.bmp").Path, 3)
Add-Type -ReferencedAssemblies System.Drawing.Common, System.Drawing.Primitives -TypeDefinition 'using System.Drawing; public static class Rows { public static int[] Last(Bitmap image, int top) { int end = -1, start = -1, blank = 0; for (int x = image.Width - 1; x >= 0; x--) { bool ink = false; for (int y = top + 5; y < top + 45 && !ink; y++) { var c = image.GetPixel(x, y); ink = c.R + c.G + c.B > 110; } if (ink) { if (end < 0) end = x; start = x; blank = 0; } else if (end >= 0 && ++blank >= 6) break; } return new[] { start, end }; } }'
"install $(App '--install' $Exe)"; Start-Sleep 8; if ((Foreground) -match 'StartMenuExperienceHost|SearchHost') { Key 0x1B; Start-Sleep 1 }; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 1; Click 1000 500
$info = New-Object Diagnostics.ProcessStartInfo 'pwsh'; $info.CreateNoWindow = $true; $info.UseShellExecute = $false; foreach ($part in '-NoProfile', '-File', "$Out\flash-windows.ps1", $wins) { $info.ArgumentList.Add($part) }; $maker = [Diagnostics.Process]::Start($info); Start-Sleep 3
Setting 'clock.position' 1; Setting 'native.seconds' 1; Setting 'clock.timesize' 18; Setting 'clock.datesize' 14; Setting 'native.combine' 0; Start-Sleep 4
Setting 'motion.speed' 100; if ($env:LOOSE) { Setting 'layout.clock' 2; Setting 'layout.clockx' 300 }; Start-Sleep 2
$random = New-Object Random 5; $lost = @(); $total = 0; $clip = New-Object Drawing.Bitmap 1300, 50; $draw = [Drawing.Graphics]::FromImage($clip)
foreach ($turn in 1..90) {
	$want = $random.Next(0, 5); foreach ($n in 1..4) { $file = "$wins\w$n"; if ($n -le $want) { if (-not (Test-Path $file)) { [void](New-Item $file) } } elseif (Test-Path $file) { Remove-Item $file } }
	Start-Sleep -Milliseconds $random.Next(500, 900); $draw.CopyFromScreen(450, 1032, 0, 0, (New-Object Drawing.Size 1300, 48)); $span = [Rows]::Last($clip, 0); $total++
	if ([math]::Abs($span[1] - $span[0] - 104) -gt 8) { $lost += "$turn($($span[1] - $span[0]))"; if ($lost.Count -le 3) { $clip.Save("$(Resolve-Path $Out)\lost-$turn.png") } }
}
Check 'clock is always drawn' (-not $lost) "$($lost.Count) of $total lost: $($lost -join ' ')"
Stop-Process $maker -Force -EA SilentlyContinue; exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
