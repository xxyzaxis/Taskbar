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
"install $(App '--install' $Exe)"; Start-Sleep 8; (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 1; Click 1000 500
$info = New-Object Diagnostics.ProcessStartInfo 'pwsh'; $info.CreateNoWindow = $true; $info.UseShellExecute = $false; foreach ($part in '-NoProfile', '-File', "$Out\flash-windows.ps1", $wins) { $info.ArgumentList.Add($part) }; $maker = [Diagnostics.Process]::Start($info); Start-Sleep 3
Setting 'clock.position' 1; Setting 'native.seconds' 1; Setting 'clock.timesize' 18; Setting 'clock.datesize' 14; Setting 'native.combine' 0; Start-Sleep 4
function Burst($name) { $sheet = New-Object Drawing.Bitmap 1300, (22 * 50); $draw = [Drawing.Graphics]::FromImage($sheet); $watch = [Diagnostics.Stopwatch]::StartNew(); $times = @(); for ($i = 0; $i -lt 22; $i++) { $times += $watch.ElapsedMilliseconds; $draw.CopyFromScreen(450, 1032, 0, ($i * 50), (New-Object Drawing.Size 1300, 48)); $spare = 90 * ($i + 1) - $watch.ElapsedMilliseconds; if ($spare -gt 0) { Start-Sleep -Milliseconds $spare } }; $draw.Dispose(); $sheet.Save("$(Resolve-Path $Out)\$name.png"); Write-Host "ROW $name $($times -join ' ')" }
[void](New-Item "$wins\w1"); Burst 'add-1'; Start-Sleep 2
[void](New-Item "$wins\w2"); Burst 'add-2'; Start-Sleep 2; Remove-Item "$wins\w2"; Burst 'close-2'; Start-Sleep 1; Remove-Item "$wins\w1"; Burst 'close-1'
Stop-Process $maker -Force -EA SilentlyContinue; exit 0
