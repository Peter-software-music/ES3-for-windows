# Mostra se o Windows ja usa a figura atual de um programa ou se ainda guarda uma antiga.
# Escreve dois resumos: o da figura que o Windows entrega para a barra de tarefas e o da figura que esta mesmo dentro do arquivo.
# Rode sempre em um processo novo: cada programa guarda as figuras que ja pediu.
#
#   pwsh tools\figura-do-windows.ps1 "C:\Program Files\ES3\ES3.exe"
param ([Parameter (Mandatory)] [string] $Arquivo)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class Figura
{
    [StructLayout (LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    struct Dados
    {
        public IntPtr Icone; public int Indice; public uint Atributos;
        [MarshalAs (UnmanagedType.ByValTStr, SizeConst = 260)] public string Nome;
        [MarshalAs (UnmanagedType.ByValTStr, SizeConst = 80)] public string Tipo;
    }
    [DllImport ("shell32.dll", CharSet = CharSet.Unicode)] static extern IntPtr SHGetFileInfo (string arquivo, uint atributos, ref Dados d, uint tamanho, uint opcoes);
    [DllImport ("shell32.dll", CharSet = CharSet.Unicode)] static extern uint ExtractIconEx (string arquivo, int indice, IntPtr[] grandes, IntPtr[] pequenos, uint quantos);
    public static IntPtr DoWindows (string arquivo)
    {
        var d = new Dados();
        return SHGetFileInfo (arquivo, 0, ref d, (uint) Marshal.SizeOf (d), 0x100) == IntPtr.Zero ? IntPtr.Zero : d.Icone;      // SHGFI_ICON, grande
    }
    public static IntPtr DoArquivo (string arquivo)
    {
        var grandes = new IntPtr[1];
        return ExtractIconEx (arquivo, 0, grandes, null, 1) > 0 ? grandes[0] : IntPtr.Zero;
    }
}
'@
foreach ($figura in [Figura]::DoWindows($Arquivo), [Figura]::DoArquivo($Arquivo)) {
    if ($figura -eq [IntPtr]::Zero) { "nenhuma"; continue }
    $b = [System.Drawing.Icon]::FromHandle($figura).ToBitmap()
    $pontos = foreach ($y in 0..($b.Height - 1)) { foreach ($x in 0..($b.Width - 1)) { $c = $b.GetPixel($x, $y); if ($c.A -gt 0) { $c.R, $c.G, $c.B } else { 0, 0, 0 } } }
    $resumo = [Security.Cryptography.SHA256]::HashData([byte[]] $pontos)
    "$($b.Width)x$($b.Height)-$([Convert]::ToHexString($resumo).Substring(0, 16))"
}
