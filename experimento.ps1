param ([string] $Caso)
$ErrorActionPreference = "Stop"
New-Item -ItemType Directory -Force novo/VST3/ES3.vst3/Contents/x86_64-win, novo/Standalone, reports/fotos, C:/aviso | Out-Null
$Saida = (Resolve-Path reports).Path
$sistema = (Get-CimInstance Win32_OperatingSystem).Caption -replace '.*(\d{4}).*', '$1'
# ---- um programa minusculo que so avisa que a figura mudou
Set-Content C:/aviso/aviso.cs @'
using System; using System.Runtime.InteropServices; using System.Threading;
class Aviso
{
    [DllImport ("shell32.dll", CharSet = CharSet.Unicode)] static extern void SHChangeNotify (int evento, uint opcoes, string a, IntPtr b);
    [DllImport ("shell32.dll", CharSet = CharSet.Unicode)] static extern void SHUpdateImage (string arquivo, int indice, uint opcoes, int figura);
    [StructLayout (LayoutKind.Sequential, CharSet = CharSet.Unicode)] struct Dados { public IntPtr Icone; public int Indice; public uint Atributos;
      [MarshalAs (UnmanagedType.ByValTStr, SizeConst = 260)] public string Nome; [MarshalAs (UnmanagedType.ByValTStr, SizeConst = 80)] public string Tipo; }
    [DllImport ("shell32.dll", CharSet = CharSet.Unicode)] static extern IntPtr SHGetFileInfo (string arquivo, uint atributos, ref Dados d, uint tamanho, uint opcoes);
    static void Tudo (string f)
    {
        var d = new Dados(); SHGetFileInfo (f, 0, ref d, (uint) Marshal.SizeOf (d), 0x4000);
        SHUpdateImage (f, 0, 0, d.Indice); SHChangeNotify (0x2000, 0x1005, f, IntPtr.Zero); SHChangeNotify (0x08000000, 0x1000, null, IntPtr.Zero);
    }
    [STAThread] static void Main (string[] a)
    {
        var modo = a[1];
        if (modo == "imagem") SHUpdateImage (a[0], 0, 0, 0);
        if (modo == "curto")  { SHUpdateImage (a[0], 0, 0, 0); SHChangeNotify (0x08000000, 0x1000, null, IntPtr.Zero); }
        if (modo == "programa") { var t = new Thread (() => { SHUpdateImage (a[0], 0, 0, 0); SHChangeNotify (0x08000000, 0x1000, null, IntPtr.Zero); }); t.Start(); Thread.Sleep (4000); }
        if (modo == "tudo")   Tudo (a[0]);
        if (modo == "fica")   { var t = new Thread (() => Tudo (a[0])); t.SetApartmentState (ApartmentState.STA); t.Start(); t.Join(); Thread.Sleep (3000); }
    }
}
'@
& "$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /out:C:\aviso\aviso.exe C:\aviso\aviso.cs
# ---- o instalador como ele e; no caso "programa", sem os avisos dele: quem avisa e outro processo, que continua aberto
$so, $modo, $vez = $Caso.Split(":")
if ($modo -eq "programa") {
    $iss = (Resolve-Path "installer/ES3.iss").Path; $t = [IO.File]::ReadAllText($iss)
    if (-not $t.Contains("if CurStep = ssPostInstall then")) { throw "o roteiro mudou" }
    [IO.File]::WriteAllText($iss, $t.Replace("if CurStep = ssPostInstall then", "if (CurStep = ssPostInstall) and False then"))
}
$base = "https://github.com/Peter-software-music/software-de-m-sica-pta/releases/download/v1.5.0"
Invoke-WebRequest "$base/ES3-1.5.0-Portatil.zip" -OutFile p.zip; Expand-Archive p.zip x
Copy-Item x/ES3.exe novo/Standalone; Copy-Item x/ES3.vst3 novo/VST3/ES3.vst3/Contents/x86_64-win
./tools/empacotar.ps1 -Origem novo -Saida dist | Out-Null
$iscc = @("${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
./tools/montar-anterior.ps1 -Commit c8a19540fbb3dc6e07e320be1728e521a704776f -Compilador $iscc -Saida anterior | Out-Null
$programa = "$env:ProgramFiles\ES3\ES3.exe"
. ./funcoes.ps1
$calado = @("/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART")
"antigo: $(Executar (Get-Item anterior/ES3-1.0.0-Instalador.exe).FullName $calado)"
if ($so -eq "varios") {
    # outros programas fixados antes do ES3, como em um computador de verdade
    $w = New-Object -ComObject WScript.Shell; $linhas = ""
    foreach ($nome in "charmap", "taskmgr", "msinfo32", "regedit", "resmon", "winver") {
        $alvo = "$env:windir\System32\$nome.exe"; if (-not (Test-Path $alvo)) { $alvo = "$env:windir\$nome.exe" }; if (-not (Test-Path $alvo)) { continue }
        $l = $w.CreateShortcut("$env:ProgramData\Microsoft\Windows\Start Menu\Programs\Prova $nome.lnk"); $l.TargetPath = $alvo; $l.Save()
        $linhas += "<taskbar:DesktopApp DesktopApplicationLinkPath=`"%ALLUSERSPROFILE%\Microsoft\Windows\Start Menu\Programs\Prova $nome.lnk`" />`n"
    }
    $corpo = (Get-Item function:FixarNaBarra).ScriptBlock.ToString()
    $alvoXml = '<taskbar:DesktopApp DesktopApplicationLinkPath="%ALLUSERSPROFILE%\Microsoft\Windows\Start Menu\Programs\ES3.lnk" />'
    if (-not $corpo.Contains($alvoXml)) { throw "layout mudou" }
    Set-Item function:FixarNaBarra ([scriptblock]::Create($corpo.Replace($alvoXml, $linhas + $alvoXml)))
}
FixarNaBarra
"apareceu: $(EsperarNaBarra { param ($n) $n -gt 300 } 40)"
Start-Sleep -Seconds 5
$relogio = [Diagnostics.Stopwatch]::StartNew()
"novo: $(Executar (Get-Item dist/ES3-1.5.3-Instalador.exe).FullName ($calado + "/LOG=$Saida\log.txt"))"
"o instalador terminou em $($relogio.Elapsed.TotalSeconds.ToString('0.0')) s; o programa foi gravado em $((Get-Date) - (Get-Item $programa).CreationTime)"
Get-Content "$Saida\log.txt" | Select-String "FIGURA|aviso.exe|Dest filename: .*ES3.exe|exit code" | ForEach-Object { "LOG $Caso $($_.Line)" }
$relogio.Restart()
if ($modo -eq "programa") { "antes de abrir o programa: $(VermelhoNaBarra)"; Start-Process C:/aviso/aviso.exe @(('"' + $programa + '"'), "programa") }
$antes = -1
while ($relogio.Elapsed.TotalSeconds -lt 20) {
    $n = VermelhoNaBarra
    if ($n -ne $antes) { "RESULTADO $sistema $Caso | aos $($relogio.Elapsed.TotalSeconds.ToString('0.0')) s: $n"; $antes = $n }
    Start-Sleep -Milliseconds 400
}
Fotografar "barra-$sistema-$($Caso -replace ':', '-').png"
if ($n -gt 50) {
    foreach ($i in 1..3) { $null = Executar C:/aviso/aviso.exe @(('"' + $programa + '"'), "curto"); Start-Sleep -Seconds 3; $n = VermelhoNaBarra; "RESULTADO $sistema $Caso | mais tudo $($i): $n"; if ($n -lt 50) { break } }
}
./tools/mostrar-fotos.ps1 -Pasta "$Saida/fotos"
