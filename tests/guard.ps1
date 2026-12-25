param([string]$Signal)
Add-Type -AssemblyName System.Windows.Forms
$source = @"
using System; using System.IO; using System.Windows.Forms; using System.Runtime.InteropServices;
public class Guard : Form {
	public static string Signal;
	[DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern bool ShutdownBlockReasonCreate(IntPtr window, string text);
	protected override void OnShown(EventArgs e) { base.OnShown(e); ShutdownBlockReasonCreate(Handle, "test"); File.WriteAllText(Signal, "ready"); }
	protected override void WndProc(ref Message m) {
		if (m.Msg == 0x11) { File.WriteAllText(Signal, "shutdown requested"); m.Result = IntPtr.Zero; System.Diagnostics.Process.Start("shutdown.exe", "/a"); return; }
		base.WndProc(ref m); } }
"@
Add-Type -TypeDefinition $source -ReferencedAssemblies System.Windows.Forms, System.Windows.Forms.Primitives, System.ComponentModel.Primitives, System.Runtime, System.Diagnostics.Process, Microsoft.Win32.Primitives, System.Drawing.Primitives
[Guard]::Signal = $Signal
$form = New-Object Guard; $form.Width = 200; $form.Height = 80
[Windows.Forms.Application]::Run($form)
