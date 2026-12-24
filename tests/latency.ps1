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
function Series($name, $count = 9, $rest = 1500) {
	Key 0x1B; Click 200 700; Start-Sleep 2
	$rows = foreach ($pass in 1..$count) { ,([Latency]::Measure($left + 40, $top + 90, 300, 260, 2500)); Key 0x1B; Start-Sleep -Milliseconds $rest }
	Write-Host ("{0,-22} first {1,5:n0} ms  settled {2,5:n0} ms  frames {3,3}  all first: {4}" -f $name, (Median ($rows | % { $_[0] })), (Median ($rows | % { $_[1] })), (Median ($rows | % { $_[2] })), (($rows | % { '{0:n0}' -f $_[0] }) -join ' '))
}
Prepare-Desktop
Key 0x5B; Start-Sleep 2; Key 0x1B; Start-Sleep 1
Series 'stock'
Series 'stock after idle' 2 25000
"install $(App '--install --startup' $Exe)"; Start-Sleep 9; Click 200 700; Start-Sleep 2
Series 'app first opens' 3
Series 'app'
Series 'app after idle' 2 25000
Setting 'motion.start' 0; Series 'app no start motion'; Setting 'motion.start' 1
Setting 'motion.enabled' 0; Series 'app no motion'; Setting 'motion.enabled' 1
Setting 'general.enabled' 0; Start-Sleep 5; Series 'app off'
exit 0
