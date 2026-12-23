param ([string] $Caso)
$ErrorActionPreference = "Stop"
New-Item -ItemType Directory -Force novo/VST3/ES3.vst3/Contents/x86_64-win, novo/Standalone, reports/fotos, C:/aviso | Out-Null
$Saida = (Resolve-Path reports).Path
$sistema = (Get-CimInstance Win32_OperatingSystem).Caption -replace '.*(\d{4}).*', '$1'
# ---- um programa minusculo que so avisa que a figura mudou
Set-Content C:/aviso/aviso.cs @'
using System; using System.Runtime.InteropServices;
class Aviso
{
    [DllImport ("shell32.dll", CharSet = CharSet.Unicode)] static extern void SHChangeNotify (int evento, uint opcoes, IntPtr a, IntPtr b);
    [DllImport ("shell32.dll", CharSet = CharSet.Unicode)] static extern void SHUpdateImage (string arquivo, int indice, uint opcoes, int figura);
    [STAThread] static void Main (string[] a) { SHUpdateImage (a[0], 0, 0, 0); if (a.Length > 1) SHChangeNotify (0x08000000, 0x1000, IntPtr.Zero, IntPtr.Zero); }
}
'@
& "$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /out:C:\aviso\aviso.exe C:\aviso\aviso.cs
# ---- a variante do instalador
$iss = (Resolve-Path "installer/ES3.iss").Path
$t = [IO.File]::ReadAllText($iss)
function Trocar ([string] $de, [string] $para) { if (-not $script:t.Contains($de)) { throw "nao achei: $de" }; $script:t = $script:t.Replace($de, $para) }
$linhaIe = 'Filename: "{sys}\ie4uinit.exe"; Parameters: "-show"; Flags: runhidden nowait runasoriginaluser skipifdoesntexist'
$chamada = "if CurStep = ssPostInstall then RenovarFigura();"
$corpo = $t.Substring($t.IndexOf("procedure RenovarFigura();")); $corpo = $corpo.Substring(0, $corpo.IndexOf("procedure CurStepChanged"))
$so = "procedure RenovarFigura();`r`nbegin`r`n  Log('FIGURA aviso'); SHUpdateImage(Programa(), 0, 0, 0);`r`nend;`r`n`r`n"
switch ($Caso) {
    "logo"       { Trocar $linhaIe ""; Trocar $chamada "" }
    "nada"       { Trocar $linhaIe ""; Trocar $chamada "" }
    "durante"    { Trocar $chamada ""; Trocar $linhaIe 'Filename: "C:\aviso\aviso.exe"; Parameters: """{app}\ES3.exe"""; Flags: runhidden runasoriginaluser' }
    "durante-tudo" { Trocar $chamada ""; Trocar $linhaIe 'Filename: "C:\aviso\aviso.exe"; Parameters: """{app}\ES3.exe"" tudo"; Flags: runhidden runasoriginaluser' }
    "inno12"     { Trocar $linhaIe ""; Trocar $chamada "if CurStep = ssPostInstall then begin Sleep(12000); RenovarFigura(); end;" }
    "inno-so"    { Trocar $linhaIe ""; Trocar $corpo $so }
    "inno12-so"  { Trocar $linhaIe ""; Trocar $corpo $so; Trocar $chamada "if CurStep = ssPostInstall then begin Sleep(12000); RenovarFigura(); end;" }
    "inno-atalho" { Trocar $linhaIe ""; Trocar $corpo @'
procedure RenovarFigura();
var
  Shell, Atalho: Variant;
  Pino: String;
begin
  Pino := ExpandConstant('{userappdata}\Microsoft\Internet Explorer\Quick Launch\User Pinned\TaskBar\ES3.lnk');
  Shell := CreateOleObject('WScript.Shell');
  Atalho := Shell.CreateShortcut(Pino);
  Atalho.IconLocation := ExpandConstant('{app}\ES3.ico,0');
  Atalho.Save;
  Log('FIGURA atalho');
  MudouArquivo($2000, $1005, Pino, 0);
end;


'@ }
}
[IO.File]::WriteAllText($iss, $t)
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
FixarNaBarra
"apareceu: $(EsperarNaBarra { param ($n) $n -gt 300 } 40)"
Start-Sleep -Seconds 5
$relogio = [Diagnostics.Stopwatch]::StartNew()
"novo: $(Executar (Get-Item dist/ES3-1.5.3-Instalador.exe).FullName ($calado + "/LOG=$Saida\log.txt"))"
"o instalador terminou em $($relogio.Elapsed.TotalSeconds.ToString('0.0')) s; o programa foi gravado em $((Get-Date) - (Get-Item $programa).CreationTime)"
Get-Content "$Saida\log.txt" | Select-String "FIGURA|aviso.exe|Dest filename: .*ES3.exe|exit code" | ForEach-Object { "LOG $Caso $($_.Line)" }
$relogio.Restart()
$alvo = @('"' + $programa + '"')
if ($Caso -eq "logo") { "aviso: $(Executar C:/aviso/aviso.exe $alvo)" }
$antes = -1
while ($relogio.Elapsed.TotalSeconds -lt 40) {
    $n = VermelhoNaBarra
    if ($n -ne $antes) { "RESULTADO $sistema $Caso | aos $($relogio.Elapsed.TotalSeconds.ToString('0.0')) s: $n"; $antes = $n }
    Start-Sleep -Milliseconds 400
}
if ($n -gt 50) {
    foreach ($i in 1..5) { $null = Executar C:/aviso/aviso.exe $alvo; Start-Sleep -Seconds 3; $n = VermelhoNaBarra; "RESULTADO $sistema $Caso | mais o aviso $($i): $n"; if ($n -lt 50) { break } }
}
