# Monta um instalador "1.0.0" para testar a atualizacao: o mesmo roteiro daquela versao, com arquivos de mentira dentro.
# O programa e uma janela vazia que tem um quadrado vermelho como figura: assim da para ver, na barra de tarefas, se a figura
# antiga continua la depois de atualizar.
#
#   tools\montar-anterior.ps1 -Commit <o da versao 1.0.0> -Compilador <ISCC.exe> -Saida anterior
param (
    [Parameter (Mandatory)] [string] $Commit,
    [Parameter (Mandatory)] [string] $Compilador,
    [string] $Saida = "anterior"
)
$ErrorActionPreference = "Stop"
$raiz = Split-Path $PSScriptRoot
New-Item -ItemType Directory -Force "$Saida/VST3/ES3.vst3/Contents/x86_64-win", "$Saida/Standalone" | Out-Null
$Saida = (Resolve-Path $Saida).Path
Set-Content "$Saida/VST3/ES3.vst3/Contents/x86_64-win/ES3.vst3" "plugin da versao 1.0.0"

# ---- a figura: um arquivo .ico com um unico PNG de 256 x 256
Add-Type -AssemblyName System.Drawing
$quadrado = [System.Drawing.Bitmap]::new(256, 256)
$g = [System.Drawing.Graphics]::FromImage($quadrado)
$g.Clear([System.Drawing.Color]::Red)
$g.Dispose()
$png = [IO.MemoryStream]::new()
$quadrado.Save($png, [System.Drawing.Imaging.ImageFormat]::Png)
$ico = [IO.BinaryWriter]::new([IO.File]::Create("$Saida\vermelho.ico"))
foreach ($n in 0, 1, 1) { $ico.Write([uint16] $n) }                               # cabecalho: uma figura
$ico.Write([byte[]] (0, 0, 0, 0)); $ico.Write([uint16] 1); $ico.Write([uint16] 32) # 256 x 256, 32 bits
$ico.Write([uint32] $png.Length); $ico.Write([uint32] 22)
$ico.Write($png.ToArray())
$ico.Close()

# ---- o programa
Set-Content "$Saida\janela.cs" @'
using System.Windows.Forms;
[assembly: System.Reflection.AssemblyTitle ("ES3")]
class Janela
{
    [System.STAThread] static void Main()
    {
        var janela = new Form { Text = "ES3" };
        janela.Icon = System.Drawing.Icon.ExtractAssociatedIcon (Application.ExecutablePath);
        Application.Run (janela);
    }
}
'@
& "$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe "/win32icon:$Saida\vermelho.ico" /r:System.Windows.Forms.dll `
    /r:System.Drawing.dll "/out:$Saida\Standalone\ES3.exe" "$Saida\janela.cs" | Out-Host
if ($LASTEXITCODE -ne 0) { throw "o programa de mentira nao compilou" }
# mais antigo que o da versao nova, como em um computador de verdade
Get-Item "$Saida\Standalone\ES3.exe", "$Saida\VST3\ES3.vst3\Contents\x86_64-win\ES3.vst3" | ForEach-Object { $_.LastWriteTime = "2026-01-15" }

# ---- o instalador, com o roteiro da epoca (a pasta "installer" e necessaria: ele usa caminhos relativos)
git -C $raiz fetch --depth 1 origin $Commit
cmd /c "git -C `"$raiz`" show ${Commit}:installer/ES3.iss > `"$raiz\installer\anterior.iss`""
try { & $Compilador /Qp /DVersao=1.0.0 "/DOrigem=$Saida" "/O$Saida" "$raiz\installer\anterior.iss" | Out-Host } finally { Remove-Item "$raiz\installer\anterior.iss" }
if ($LASTEXITCODE -ne 0) { throw "o Inno Setup falhou com o codigo $LASTEXITCODE" }
