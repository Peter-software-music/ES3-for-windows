# os avisos ao Windows, um por um
param ([string] $Quais, [string] $Arquivo)
Add-Type -Namespace Avisos -Name Shell -MemberDefinition @'
[DllImport ("shell32.dll", CharSet = CharSet.Unicode)] public static extern void SHChangeNotify (int evento, uint opcoes, string arquivo, IntPtr nada);
[DllImport ("shell32.dll", CharSet = CharSet.Unicode)] public static extern void SHUpdateImage (string arquivo, int indice, uint opcoes, int figura);
[StructLayout (LayoutKind.Sequential, CharSet = CharSet.Unicode)] public struct Dados { public IntPtr Icone; public int Indice; public uint Atributos;
  [MarshalAs (UnmanagedType.ByValTStr, SizeConst = 260)] public string Nome; [MarshalAs (UnmanagedType.ByValTStr, SizeConst = 80)] public string Tipo; }
[DllImport ("shell32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr SHGetFileInfo (string arquivo, uint atributos, ref Dados d, uint tamanho, uint opcoes);
public static int Indice (string arquivo) { var d = new Dados(); SHGetFileInfo (arquivo, 0, ref d, (uint) Marshal.SizeOf (d), 0x4000); return d.Indice; }
'@
"processo de $([IntPtr]::Size * 8) bits, indice $([Avisos.Shell]::Indice($Arquivo))"
foreach ($q in $Quais.Split(",")) {
    switch ($q) {
        "imagem" { $i = [Avisos.Shell]::Indice($Arquivo); "indice $i"; [Avisos.Shell]::SHUpdateImage($Arquivo, 0, 0, $i) }
        "item"   { [Avisos.Shell]::SHChangeNotify(0x2000, 0x1005, $Arquivo, [IntPtr]::Zero) }
        "geral"  { [Avisos.Shell]::SHChangeNotify(0x08000000, 0x1000, $null, [IntPtr]::Zero) }
    }
    "enviado: $q"
}
