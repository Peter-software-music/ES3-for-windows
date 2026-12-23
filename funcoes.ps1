$casos = [System.Collections.Generic.List[object]]::new()
function Testar ([string] $nome, [scriptblock] $corpo) {
    $relogio = [Diagnostics.Stopwatch]::StartNew()
    $falha = $null
    try { & $corpo | Out-Host } catch { $falha = "$_" }
    $casos.Add([pscustomobject] @{ nome = $nome; segundos = $relogio.Elapsed.TotalSeconds; falha = $falha })
    if ($falha) { Write-Host "FALHOU  $nome`n        $falha" -ForegroundColor Red } else { Write-Host "ok      $nome" }
}
function Exigir ($condicao, [string] $mensagem) { if (-not $condicao) { throw $mensagem } }

function Executar ([string] $arquivo, [string[]] $argumentos, [int] $limite = 120) {
    $p = Start-Process $arquivo -ArgumentList $argumentos -PassThru
    $null = $p.Handle                                      # sem isto o codigo de saida pode vir vazio
    if (-not $p.WaitForExit($limite * 1000)) { $p.Kill(); throw "$arquivo nao terminou em $limite s" }
    return $p.ExitCode
}
function Instalar ([string] $registroDeTexto) {
    return Executar $Instalador @("/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART", "/LOG=`"$Saida\$registroDeTexto`"")
}
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;

// Le e aciona as janelas de outros programas pelos textos que estao na tela.
public static class Tela
{
    delegate bool Visita (IntPtr janela, IntPtr dado);
    [StructLayout (LayoutKind.Sequential)] public struct Area { public int Esquerda, Topo, Direita, Base; }
    [DllImport ("user32.dll")] static extern bool EnumWindows (Visita v, IntPtr dado);
    [DllImport ("user32.dll")] static extern bool EnumChildWindows (IntPtr janela, Visita v, IntPtr dado);
    [DllImport ("user32.dll")] static extern bool IsWindowVisible (IntPtr janela);
    [DllImport ("user32.dll")] static extern bool IsWindowEnabled (IntPtr janela);
    [DllImport ("user32.dll")] static extern IntPtr GetParent (IntPtr janela);
    [DllImport ("user32.dll")] static extern int GetDlgCtrlID (IntPtr janela);
    [DllImport ("user32.dll")] static extern bool SetForegroundWindow (IntPtr janela);
    [DllImport ("user32.dll")] static extern bool GetWindowRect (IntPtr janela, out Area area);
    [DllImport ("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName (IntPtr janela, StringBuilder texto, int tamanho);
    [DllImport ("user32.dll", CharSet = CharSet.Unicode)] static extern bool PostMessage (IntPtr janela, uint mensagem, IntPtr w, IntPtr l);
    [DllImport ("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr SendMessageTimeout (IntPtr janela, uint mensagem, IntPtr w, StringBuilder l, uint opcoes, uint prazo, out IntPtr resultado);

    static string Texto (IntPtr janela)
    {
        var s = new StringBuilder (4096);
        IntPtr r;
        SendMessageTimeout (janela, 0x000D, (IntPtr) s.Capacity, s, 2, 1000, out r);                       // WM_GETTEXT
        return s.ToString().Replace ("&", "");
    }
    static List<IntPtr> Visiveis (IntPtr janela)
    {
        var lista = new List<IntPtr>();
        Visita v = (w, _) => { if (IsWindowVisible (w)) lista.Add (w); return true; };
        if (janela == IntPtr.Zero) EnumWindows (v, IntPtr.Zero); else EnumChildWindows (janela, v, IntPtr.Zero);
        return lista;
    }

    // A janela em que o texto procurado esta visivel agora, ou zero.
    public static IntPtr Procurar (string texto)
    {
        foreach (var j in Visiveis (IntPtr.Zero))
        {
            if (Regex.IsMatch (Texto (j), texto)) return j;
            foreach (var f in Visiveis (j)) if (Regex.IsMatch (Texto (f), texto)) return j;
        }
        return IntPtr.Zero;
    }
    public static bool Pode (IntPtr janela, string botao)
    {
        foreach (var f in Visiveis (janela)) if (IsWindowEnabled (f) && Regex.IsMatch (Texto (f), botao)) return true;
        return false;
    }
    public static bool Clicar (IntPtr janela, string botao)
    {
        foreach (var f in Visiveis (janela))
            if (IsWindowEnabled (f) && Regex.IsMatch (Texto (f), botao))
                return PostMessage (GetParent (f), 0x0111, (IntPtr) (GetDlgCtrlID (f) & 0xFFFF), f);        // WM_COMMAND, BN_CLICKED
        return false;
    }
    // Desce ate a opcao seguinte de uma lista do assistente e a marca, com as setas e a barra de espaco.
    public static bool MarcarSeguinte (IntPtr janela)
    {
        foreach (var f in Visiveis (janela))
        {
            var classe = new StringBuilder (256);
            GetClassName (f, classe, classe.Capacity);
            if (classe.ToString() != "TNewCheckListBox") continue;
            foreach (int tecla in new[] { 0x28, 0x20 })
            {
                PostMessage (f, 0x0100, (IntPtr) tecla, (IntPtr) 1);
                PostMessage (f, 0x0101, (IntPtr) tecla, new IntPtr (unchecked ((int) 0xC0000001)));
            }
            return true;
        }
        return false;
    }
    public static Area Medir (IntPtr janela)
    {
        Area a;
        SetForegroundWindow (janela);
        GetWindowRect (janela, out a);
        return a;
    }
}
'@

function Fotografar ([string] $nome, [IntPtr] $janela = [IntPtr]::Zero) {
    $area = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    if ($janela -ne [IntPtr]::Zero) {
        $a = [Tela]::Medir($janela)
        $area = [System.Drawing.Rectangle]::Intersect($area, [System.Drawing.Rectangle]::FromLTRB($a.Esquerda, $a.Topo, $a.Direita, $a.Base))
        Start-Sleep -Milliseconds 500
    }
    $foto = [System.Drawing.Bitmap]::new($area.Width, $area.Height)
    $g = [System.Drawing.Graphics]::FromImage($foto)
    $g.CopyFromScreen($area.Location, [System.Drawing.Point]::Empty, $area.Size)
    $foto.Save("$Saida\fotos\$nome", [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose(); $foto.Dispose()
}
function Esperar ([string] $texto, [int] $limite = 60) {
    for ($i = 0; $i -lt 4 * $limite; ++$i) {
        $janela = [Tela]::Procurar($texto)
        if ($janela -ne [IntPtr]::Zero) { return $janela }
        Start-Sleep -Milliseconds 250
    }
    Fotografar "erro-nao-apareceu.png"
    throw "nao apareceu na tela: $texto"
}
# Fixa o ES3 na barra de tarefas, como tanta gente faz, pela politica de layout do Windows: e o unico caminho sem o mouse.
$politicas = "HKLM:\Software\Policies\Microsoft\Windows\Explorer", "HKCU:\Software\Policies\Microsoft\Windows\Explorer"
function RecomecarExplorador {
    Stop-Process -Name explorer -Force -ErrorAction SilentlyContinue
    for ($i = 0; $i -lt 20 -and -not (Get-Process explorer -ErrorAction SilentlyContinue); ++$i) { Start-Sleep -Milliseconds 500 }
    if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Process explorer }
}
function FixarNaBarra {
    $layout = "$env:ProgramData\es3-barra.xml"
    Set-Content $layout @'
<?xml version="1.0" encoding="utf-8"?>
<LayoutModificationTemplate xmlns="http://schemas.microsoft.com/Start/2014/LayoutModification" xmlns:defaultlayout="http://schemas.microsoft.com/Start/2014/FullDefaultLayout" xmlns:start="http://schemas.microsoft.com/Start/2014/StartLayout" xmlns:taskbar="http://schemas.microsoft.com/Start/2014/TaskbarLayout" Version="1">
  <CustomTaskbarLayoutCollection PinListPlacement="Replace">
    <defaultlayout:TaskbarLayout><taskbar:TaskbarPinList>
      <taskbar:DesktopApp DesktopApplicationLinkPath="%ALLUSERSPROFILE%\Microsoft\Windows\Start Menu\Programs\ES3.lnk" />
    </taskbar:TaskbarPinList></defaultlayout:TaskbarLayout>
  </CustomTaskbarLayoutCollection>
</LayoutModificationTemplate>
'@
    foreach ($p in $politicas) {
        New-Item $p -Force | Out-Null
        Set-ItemProperty $p LockedStartLayout 1 -Type DWord
        Set-ItemProperty $p StartLayoutFile $layout -Type ExpandString
    }
    RecomecarExplorador
}
# Pontos vermelhos na barra de tarefas (a figura do ES3 antigo destes testes e um quadrado vermelho de 24 x 24). A ponta direita
# fica de fora: o Windows mostra ali um sinal vermelho quando nao ha som ou rede.
function VermelhoNaBarra {
    $tela = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $faixa = [System.Drawing.Bitmap]::new([int] ($tela.Width * 0.78), 48)
    $g = [System.Drawing.Graphics]::FromImage($faixa)
    $g.CopyFromScreen($tela.Left, $tela.Bottom - 48, 0, 0, $faixa.Size)
    $n = 0
    for ($y = 0; $y -lt 48; ++$y) { for ($x = 0; $x -lt $faixa.Width; ++$x) { $c = $faixa.GetPixel($x, $y); if ($c.R -gt 200 -and $c.G -lt 60 -and $c.B -lt 60) { ++$n } } }
    $g.Dispose(); $faixa.Dispose()
    return $n
}
function EsperarNaBarra ([scriptblock] $certo, [int] $limite = 20) {
    for ($i = 0; $i -lt $limite; ++$i) { $n = VermelhoNaBarra; if (& $certo $n) { return $true }; Start-Sleep -Seconds 1 }
    Write-Host "pontos vermelhos na barra: $n"
    return $false
}
function Clicar ([IntPtr] $janela, [string] $botao) { Exigir ([Tela]::Clicar($janela, $botao)) "nao ha um botao $botao" }
function VersaoInstalada { return (Get-ItemProperty $registro -ErrorAction SilentlyContinue).DisplayVersion }
function ExigirSemRestos {
    for ($i = 0; $i -lt 40 -and (Test-Path "$env:ProgramFiles\ES3"); ++$i) { Start-Sleep -Milliseconds 250 }
    foreach ($resto in $plugin, "$env:ProgramFiles\ES3", $atalho, $registro, (Split-Path $ajustes[0])) { Exigir (-not (Test-Path $resto)) "restou $resto" }
    Exigir ((Get-FileHash $vizinho).Hash -eq $antes) "o arquivo de outro fabricante foi alterado"
    Exigir (Test-Path "$presets\Meu som.es3") "os presets do usuario foram apagados"
}

