# um aviso ao Windows, em um processo novo
param ([string] $Aviso, [string] $Arquivo, [string] $Icone)
Add-Type -Namespace Avisos -Name Shell -MemberDefinition @'
[DllImport ("shell32.dll", CharSet = CharSet.Unicode)] public static extern void SHChangeNotify (int evento, uint opcoes, string arquivo, IntPtr nada);
[DllImport ("shell32.dll", CharSet = CharSet.Unicode)] public static extern void SHUpdateImage (string arquivo, int indice, uint opcoes, int figura);
[StructLayout (LayoutKind.Sequential, CharSet = CharSet.Unicode)] public struct Dados { public IntPtr Icone; public int Indice; public uint Atributos;
  [MarshalAs (UnmanagedType.ByValTStr, SizeConst = 260)] public string Nome; [MarshalAs (UnmanagedType.ByValTStr, SizeConst = 80)] public string Tipo; }
[DllImport ("shell32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr SHGetFileInfo (string arquivo, uint atributos, ref Dados d, uint tamanho, uint opcoes);
public static int Indice (string arquivo) { var d = new Dados(); SHGetFileInfo (arquivo, 0, ref d, (uint) Marshal.SizeOf (d), 0x4000); return d.Indice; }
'@
$relogio = [Diagnostics.Stopwatch]::StartNew()
switch -Regex ($Aviso) {
    "^certa$"      { $i = [Avisos.Shell]::Indice($Arquivo); [Avisos.Shell]::SHUpdateImage($Arquivo, 0, 0, $i); "  indice deste processo: $i" }
    "^(-?\d+)$"    { [Avisos.Shell]::SHUpdateImage($Arquivo, 0, 0, [int] $Matches[1]) }
    "^todas$"      { foreach ($i in 0..999) { [Avisos.Shell]::SHUpdateImage($Arquivo, 0, 0, $i) } }
    "^item$"       { [Avisos.Shell]::SHChangeNotify(0x2000, 0x1005, $Arquivo, [IntPtr]::Zero) }
    "^geral$"      { [Avisos.Shell]::SHChangeNotify(0x08000000, 0x1000, $null, [IntPtr]::Zero) }
    "^atalho$"     { $w = New-Object -ComObject WScript.Shell; $l = $w.CreateShortcut($Arquivo); "  antes: destino '$($l.TargetPath)' figura '$($l.IconLocation)'"; $l.IconLocation = "$Icone,0"; $l.Save() }
    "^atalhoitem$" { $w = New-Object -ComObject WScript.Shell; $l = $w.CreateShortcut($Arquivo); $l.IconLocation = "$Icone,0"; $l.Save(); [Avisos.Shell]::SHChangeNotify(0x2000, 0x1005, $Arquivo, [IntPtr]::Zero) }
}
"  $Aviso em $($relogio.ElapsedMilliseconds) ms"
