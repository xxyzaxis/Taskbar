. ./tests/Common.ps1
Add-Type @'
using System; using System.Diagnostics; using System.Text; using System.Runtime.InteropServices; using System.Threading;
public static class Opening {
	[DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr w); [DllImport("gdi32.dll")] static extern IntPtr CreateCompatibleDC(IntPtr d); [DllImport("gdi32.dll")] static extern IntPtr SelectObject(IntPtr d, IntPtr o);
	[DllImport("gdi32.dll")] static extern bool BitBlt(IntPtr d, int x, int y, int w, int h, IntPtr s, int sx, int sy, int r); [DllImport("gdi32.dll")] static extern IntPtr CreateDIBSection(IntPtr d, ref BMI i, int u, out IntPtr bits, IntPtr s, int o);
	[DllImport("user32.dll")] static extern void keybd_event(byte k, byte s, uint f, UIntPtr e); [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow(); [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr w, StringBuilder s, int n);
	[StructLayout(LayoutKind.Sequential)] struct BMI { public int Size, W, H; public short Planes, Bits; public int C, SI, X, Y, U, I; public int P; }
	public static double[] Measure(int x, int y, int w, int h) {
		IntPtr screen = GetDC(IntPtr.Zero), memory = CreateCompatibleDC(screen), bits; var info = new BMI { Size = 40, W = w, H = -h, Planes = 1, Bits = 32 };
		SelectObject(memory, CreateDIBSection(memory, ref info, 0, out bits, IntPtr.Zero, 0)); var now = new int[w * h]; var name = new StringBuilder(64);
		var clock = Stopwatch.StartNew(); keybd_event(0x5B, 0, 0, UIntPtr.Zero); keybd_event(0x5B, 0, 2, UIntPtr.Zero); double front = -1, shown = -1;
		while (clock.ElapsedMilliseconds < 4000 && (front < 0 || shown < 0)) {
			if (front < 0) { GetClassNameW(GetForegroundWindow(), name, 64); if (name.ToString() == "Windows.UI.Core.CoreWindow") front = clock.Elapsed.TotalMilliseconds; }
			BitBlt(memory, 0, 0, w, h, screen, x, y, 0xCC0020); Marshal.Copy(bits, now, 0, now.Length); int black = 0; foreach (var p in now) if ((p & 0xFCFCFC) == 0) black++;
			if (shown < 0 && black > now.Length * .97) shown = clock.Elapsed.TotalMilliseconds; Thread.Sleep(1); }
		return new[] { front, shown }; } }
'@
$wide = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'; $left, $bottom = if ($wide) { 543, 1000 } else { 639, 990 }
function Middle($values) { $sorted = @($values | Sort-Object); $sorted[[int][math]::Floor($sorted.Count / 2)] }
function Spare-Desk { (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep -Milliseconds 500; Click 1700 60; Move-To 1700 40 }
$script:Found = @{}
function Series($name) {
	$rows = foreach ($pass in 1..7) { (New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep -Milliseconds 500; Click 1700 60; Move-To 1700 40; Start-Sleep 4; ,([Opening]::Measure($left + 3, $bottom - 300, 18, 200)); Start-Sleep -Milliseconds 500; Key 0x1B; Start-Sleep -Milliseconds 500 }
	$script:Found[$name] = Middle ($rows | % { $_[1] }); Write-Host ("LAG {0,-12} focus {1,5:n0} ms  shown {2,5:n0} ms  all: {3}" -f $name, (Middle ($rows | % { $_[0] })), $Found[$name], (($rows | % { '{0:n0}' -f $_[1] }) -join ' '))
}
$desk = [Environment]::GetFolderPath('Desktop'); $maker = New-Object -ComObject WScript.Shell; foreach ($n in 1..30) { $link = $maker.CreateShortcut("$desk\Item $n.lnk"); $link.TargetPath = "$env:SystemRoot\System32\notepad.exe"; $link.Save() }
Prepare-Desktop
"install $(App '--install --startup' $Exe)"; Start-Sleep 9
Series 'no scene'
Key 0x5B; Start-Sleep 2; $gear = if ($wide) { 1260, 987 } else { 1162, 985 }; Click $gear[0] $gear[1]; Start-Sleep 1; Click ($left + 70) ($(if ($wide) { 154 } else { 294 }) + 95 + 185); Start-Sleep 2; [void](Shot 'left-open'); Key 0x1B; Start-Sleep 1
Series 'left open'
Key 0x5B; Start-Sleep 2; [void](Shot 'reopened'); Key 0x1B; Start-Sleep 1
Setting 'desktop.style' 1; Start-Sleep 5; Series 'planet'
Setting 'desktop.style' 2; Start-Sleep 2; Series 'saturn'
Check 'scene does not slow down Start' ($Found['planet'] -gt 0 -and $Found['planet'] -le $Found['no scene'] + 80 -and $Found['saturn'] -le $Found['no scene'] + 80) "$([int]$Found['planet']) and $([int]$Found['saturn']) ms, $([int]$Found['no scene']) ms without a scene"
Spare-Desk; Start-Sleep 4; Key 0x5B, 0x10, 0x53; Start-Sleep 3; [void](Shot 'snip'); Setting 'general.dump' 77; $head = Get-Content "$Data\desktop-state.txt" -TotalCount 1; Check 'a screenshot shortcut keeps the scene' ($head -match 'phase 2') $head
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
