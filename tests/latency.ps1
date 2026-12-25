. ./tests/Common.ps1
Add-Type @'
using System; using System.Diagnostics; using System.Runtime.InteropServices; using System.Threading;
public static class Latency {
	[DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr w); [DllImport("user32.dll")] static extern int ReleaseDC(IntPtr w, IntPtr d);
	[DllImport("gdi32.dll")] static extern IntPtr CreateCompatibleDC(IntPtr d); [DllImport("gdi32.dll")] static extern IntPtr SelectObject(IntPtr d, IntPtr o);
	[DllImport("gdi32.dll")] static extern bool BitBlt(IntPtr d, int x, int y, int w, int h, IntPtr s, int sx, int sy, int r);
	[DllImport("gdi32.dll")] static extern IntPtr CreateDIBSection(IntPtr d, ref BMI i, int u, out IntPtr bits, IntPtr s, int o);
	[DllImport("user32.dll")] static extern void keybd_event(byte k, byte s, uint f, UIntPtr e);
	[StructLayout(LayoutKind.Sequential)] struct BMI { public int Size, W, H; public short Planes, Bits; public int C, SI, X, Y, U, I; public int P; }
	public static double[] Measure(int x, int y, int w, int h, int span) {
		IntPtr screen = GetDC(IntPtr.Zero), memory = CreateCompatibleDC(screen), bits; var info = new BMI { Size = 40, W = w, H = -h, Planes = 1, Bits = 32 };
		SelectObject(memory, CreateDIBSection(memory, ref info, 0, out bits, IntPtr.Zero, 0));
		int[] basis = new int[w * h], now = new int[w * h], last = new int[w * h];
		BitBlt(memory, 0, 0, w, h, screen, x, y, 0xCC0020); Marshal.Copy(bits, basis, 0, basis.Length); Array.Copy(basis, last, basis.Length);
		var clock = Stopwatch.StartNew(); keybd_event(0x5B, 0, 0, UIntPtr.Zero); keybd_event(0x5B, 0, 2, UIntPtr.Zero);
		double first = -1, settled = -1; int frames = 0;
		while (clock.ElapsedMilliseconds < span) {
			BitBlt(memory, 0, 0, w, h, screen, x, y, 0xCC0020); Marshal.Copy(bits, now, 0, now.Length); double time = clock.Elapsed.TotalMilliseconds;
			int moved = 0, changed = 0; for (int i = 0; i < now.Length; i += 7) { if (now[i] != basis[i]) moved++; if (now[i] != last[i]) changed++; }
			if (first < 0 && moved > now.Length / 70) first = time; if (changed > now.Length / 700) { settled = time; frames++; }
			Array.Copy(now, last, now.Length); Thread.Sleep(1); }
		ReleaseDC(IntPtr.Zero, screen); return new[] { first, settled, frames }; } }
'@
$wide = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'
$left, $top = if ($wide) { 543, 154 } else { 639, 294 }
function Median($values) { $sorted = @($values | Sort-Object); $sorted[[int][math]::Floor($sorted.Count / 2)] }
function Series($name, $count = 8, $rest = 900) {
	Key 0x1B; Click 200 700; Start-Sleep 2
	$rows = foreach ($pass in 1..$count) { ,([Latency]::Measure($left + 40, $top + 90, 300, 260, 1500)); Key 0x1B; Start-Sleep -Milliseconds $rest }
	$script:Medians[$name] = (Median ($rows | % { $_[0] })), (Median ($rows | % { $_[1] }))
	Write-Host ("{0,-22} first {1,5:n0} ms  settled {2,5:n0} ms  frames {3,3}  all first: {4}" -f $name, (Median ($rows | % { $_[0] })), (Median ($rows | % { $_[1] })), (Median ($rows | % { $_[2] })), (($rows | % { '{0:n0}' -f $_[0] }) -join ' '))
}
$script:Medians = @{}
Prepare-Desktop
[void][Native]::SystemParametersInfo(0x1043, 0, [IntPtr]1, 3)
Get-Process StartMenuExperienceHost | Stop-Process -Force; Start-Sleep 5
Key 0x5B; Start-Sleep 2; Key 0x1B; Start-Sleep 1
Series 'stock'
"install $(App '--install --startup' $Exe)"; Start-Sleep 9; Click 200 700; Start-Sleep 2
Series 'default'
[void](Shot 'before-place')
foreach ($style in 0, 1, 2, 8) { Setting 'open.style' $style; Series "style $style" 7 700 }
Setting 'open.style' 2; Setting 'clock.position' 1; Series 'centered clock' 7 700
Key 0x5B; Start-Sleep 1; [void](Shot 'open-default'); Key 0x1B; Start-Sleep 1
Setting 'open.place' 1; Key 0x5B; Start-Sleep 1; [void](Shot 'open-middle'); Click $(if ($wide) { 1260 } else { 1162 }) $(if ($wide) { 917 } else { 832 }); Start-Sleep 1; Click ($left + 70) $(if ($wide) { 401 } else { 471 }); Start-Sleep 1; [void](Shot 'motion-page'); Key 0x1B; Start-Sleep 1; Setting 'open.place' 0
Get-Content "$Data\shell-1.log"
Check 'opens as fast as stock' ($Medians['default'][0] -le $Medians['stock'][0] + 60) "$($Medians['default'][0]) ms, stock $($Medians['stock'][0]) ms"
Check 'instant style settles no later than stock' ($Medians['style 0'][1] -le $Medians['stock'][1] + 40) "$($Medians['style 0'][1]) ms, stock $($Medians['stock'][1]) ms"
exit $(if ($script:Results | ? { -not $_.Pass }) { 1 } else { 0 })
