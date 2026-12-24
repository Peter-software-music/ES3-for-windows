# Testa no Windows o que o usuario vai receber: o instalador, o programa independente e a remocao.
# Cada verificacao vira um caso em um arquivo JUnit; nada aqui e escrito a mao.
#
#   tools\testar-windows.ps1 -Instalador dist\ES3-1.5.3-Instalador.exe -Anterior ES3-1.0.0-Instalador.exe
#                            -Hospedeiro build\...\es3_host_test.exe -Saida reports
#
# Instala, substitui e remove o ES3 deste computador: foi feito para o servidor de testes.
param (
    [Parameter (Mandatory)] [string] $Instalador,
    [Parameter (Mandatory)] [string] $Anterior,            # o instalador da 1.0.0, para testar a atualizacao
    [Parameter (Mandatory)] [string] $Hospedeiro,
    [string] $Saida = "reports"
)
$ErrorActionPreference = "Stop"
$Instalador = (Resolve-Path $Instalador).Path
$Anterior = (Resolve-Path $Anterior).Path
$Hospedeiro = (Resolve-Path $Hospedeiro).Path
New-Item -ItemType Directory -Force $Saida, "$Saida/fotos" | Out-Null
$Saida = (Resolve-Path $Saida).Path

$plugin    = "$env:ProgramFiles\Common Files\VST3\ES3.vst3"
$programa  = "$env:ProgramFiles\ES3\ES3.exe"
$atalho    = "$env:ProgramData\Microsoft\Windows\Start Menu\Programs\ES3.lnk"
$ajustes   = "ES3.settings", "Preferencias.xml", "Versao nova.xml", "Presets de fabrica.txt", "Digiwaves de fabrica.txt" | ForEach-Object { "$env:APPDATA\ES3\$_" }
$presets   = Join-Path ([Environment]::GetFolderPath("MyDocuments")) "ES3\Presets"
$registro  = "HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\{5F0C6D2E-8A53-4B0B-9C6E-E53A11F0E531}_is1"
$vizinho   = "$env:ProgramFiles\Common Files\VST3\OutroPlugin.vst3"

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

# ------------------------------------------------------------------ preparacao: um computador que ja tem outras coisas
New-Item -ItemType Directory -Force (Split-Path $vizinho) | Out-Null
Set-Content $vizinho "arquivo de outro fabricante"
$antes = (Get-FileHash $vizinho).Hash
New-Item -ItemType Directory -Force $presets | Out-Null
Set-Content "$presets\Meu som.es3" "ES3 preset"
New-Item -ItemType Directory -Force "$plugin\Contents\x86_64-win" | Out-Null      # copia manual antiga, em formato de pasta
Set-Content "$plugin\Contents\x86_64-win\ES3.vst3" "versao antiga"

# ------------------------------------------------------------------ instalar
Testar "Instalar em silencio, por cima de uma copia manual antiga" {
    $codigo = Instalar "instalacao.log"
    Exigir ($codigo -eq 0) "o instalador terminou com o codigo $codigo"
}
Testar "Os arquivos estao nas pastas certas" {
    Exigir (Test-Path $plugin -PathType Leaf) "faltou $plugin"
    Exigir (Test-Path $programa -PathType Leaf) "faltou $programa"
    Exigir (Test-Path $atalho) "faltou o atalho no menu Iniciar"
    Exigir ((Get-Content "$env:ProgramFiles\ES3\ES3-instalado.txt" -Raw) -match '^\d{14}') "faltou o carimbo da instalacao"
    foreach ($f in "LEIA-ME.txt", "READ-ME.txt", "TERMOS-DE-USO.txt", "TERMS-OF-USE.txt", "ES3.ico", "Licencas\ES3-AGPL-3.0.txt") {
        Exigir (Test-Path "$env:ProgramFiles\ES3\$f") "faltou $f"
    }
    "{0:N0} bytes  {1}" -f (Get-Item $plugin).Length, $plugin
    "{0:N0} bytes  {1}" -f (Get-Item $programa).Length, $programa
}
Testar "O atalho usa a figura do disco" {
    Exigir ((New-Object -ComObject WScript.Shell).CreateShortcut($atalho).IconLocation -like "*\ES3\ES3.ico*") "o atalho nao usa ES3.ico"
}
Testar "O ES3 aparece em Aplicativos instalados do Windows" {
    $item = Get-ItemProperty $registro
    Exigir ($item.DisplayName -eq "ES3") "nome inesperado: $($item.DisplayName)"
    Exigir ($item.DisplayVersion) "sem versao"
    "versao $($item.DisplayVersion)"
}
Testar "Nenhuma dependencia externa alem das bibliotecas do proprio Windows" {
    $dumpbin = Get-Command dumpbin.exe -ErrorAction SilentlyContinue
    Exigir $dumpbin "dumpbin nao encontrado"
    foreach ($f in $plugin, $programa) {
        $dlls = & $dumpbin.Source /nologo /dependents $f | Where-Object { $_ -match '^\s+(\S+\.dll)\s*$' } | ForEach-Object { $Matches[1] }
        # Pede ao Windows que carregue cada biblioteca apenas da pasta do sistema. Procurar o arquivo nao serve:
        # nomes "api-ms-win-..." sao apelidos que o Windows resolve sozinho, sem um arquivo com esse nome.
        $faltando = $dlls | Where-Object {
            $h = [IntPtr]::Zero
            -not [Runtime.InteropServices.NativeLibrary]::TryLoad($_, [object].Assembly, [Runtime.InteropServices.DllImportSearchPath]::System32, [ref] $h)
        }
        Exigir $dlls "nao foi possivel ler as dependencias de $f"
        $externas = $dlls | Where-Object { $_ -match '^(vcruntime|msvcp|concrt|ucrtbase)' }
        Exigir (-not $faltando) "$f precisa de: $faltando"
        Exigir (-not $externas) "$f precisa do Visual C++ Redistributable: $externas"
        "$(Split-Path $f -Leaf): $($dlls -join ', ')"
    }
}

# ------------------------------------------------------------------ usar
Testar "O VST3 instalado funciona no hospedeiro de teste" {
    $env:ES3_FOTOS = "$Saida\fotos"
    & $Hospedeiro $plugin --reporter console --reporter "JUnit::out=$Saida\hospedeiro-instalado.xml" | Tee-Object "$Saida\hospedeiro-instalado.log" | Out-Host
    Exigir ($LASTEXITCODE -eq 0) "o hospedeiro terminou com o codigo $LASTEXITCODE"
}
Testar "O programa independente abre, responde e fecha" {
    $p = Start-Process $programa -PassThru
    $null = $p.Handle
    for ($i = 0; $i -lt 60 -and $p.MainWindowHandle -eq 0; ++$i) { Start-Sleep -Milliseconds 500; $p.Refresh() }
    Exigir ($p.MainWindowHandle -ne 0) "a janela nao apareceu em 30 s"
    Start-Sleep -Seconds 4
    $p.Refresh()
    Exigir $p.Responding "a janela nao responde"
    Exigir ($p.MainWindowTitle -match "ES3") "titulo inesperado: $($p.MainWindowTitle)"
    Fotografar "programa-independente.png"                 # a tela inteira: mostra tambem a barra de tarefas
    $j = [Tela]::Medir($p.MainWindowHandle)
    $livre = [System.Windows.Forms.Screen]::PrimaryScreen.WorkingArea
    "janela de $($j.Direita - $j.Esquerda) x $($j.Base - $j.Topo) em uma area livre de $($livre.Width) x $($livre.Height)"
    Exigir ($j.Topo -ge $livre.Top -and $j.Base -le $livre.Bottom -and $j.Esquerda -ge $livre.Left -and $j.Direita -le $livre.Right) "a janela nao cabe na tela"
    $p.CloseMainWindow() | Out-Null
    Exigir ($p.WaitForExit(15000)) "nao fechou em 15 s"
    Exigir ($p.ExitCode -eq 0) "terminou com o codigo $($p.ExitCode)"
}

# ------------------------------------------------------------------ atualizar
Testar "Com o plugin em uso, a atualizacao para sem estragar nada" {
    $hash = (Get-FileHash $plugin).Hash
    $aberto = [IO.File]::Open($plugin, "Open", "Read", "Read")
    try { $codigo = Instalar "instalacao-em-uso.log" } finally { $aberto.Dispose() }
    Exigir ($codigo -ne 0) "deveria ter recusado"
    Exigir ((Get-FileHash $plugin).Hash -eq $hash) "o arquivo foi alterado"
    "recusou com o codigo $codigo"
}
Testar "Atualizar por cima da versao instalada" {
    $carimbo = Get-Content "$env:ProgramFiles\ES3\ES3-instalado.txt" -Raw
    $codigo = Instalar "atualizacao.log"
    Exigir ($codigo -eq 0) "o instalador terminou com o codigo $codigo"
    Exigir (Test-Path $plugin -PathType Leaf) "o plugin sumiu"
    Exigir ((Get-Content "$env:ProgramFiles\ES3\ES3-instalado.txt" -Raw) -ne $carimbo) "as boas-vindas nao voltariam depois de instalar de novo"
}

# ------------------------------------------------------------------ remover
Testar "Desinstalar sem deixar restos e sem tocar no que nao e do ES3" {
    New-Item -ItemType Directory -Force (Split-Path $ajustes[0]) | Out-Null
    foreach ($a in $ajustes) { if (-not (Test-Path $a)) { Set-Content $a "teste" } }
    $codigo = Executar "$env:ProgramFiles\ES3\unins000.exe" @("/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART")
    Exigir ($codigo -eq 0) "o desinstalador terminou com o codigo $codigo"
    ExigirSemRestos
}

# ------------------------------------------------------------------ o assistente, pagina por pagina, como uma pessoa faria
Testar "Quem tem o ES3 1.0.0 atualiza pelo assistente" {
    $codigo = Executar $Anterior @("/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART")
    Exigir ($codigo -eq 0) "o instalador da 1.0.0 terminou com o codigo $codigo"
    Exigir ((VersaoInstalada) -eq "1.0.0") "a 1.0.0 nao foi reconhecida: $(VersaoInstalada)"
    $velho = (Get-FileHash $plugin).Hash
    $blocos = @(Get-Process notepad* -ErrorAction SilentlyContinue).Id
    FixarNaBarra
    Exigir (EsperarNaBarra { param ($n) $n -gt 300 } 40) "o ES3 antigo nao apareceu na barra de tarefas"
    Fotografar "barra-1-antes.png"

    $p = Start-Process $Instalador -ArgumentList "/LANG=ptbr" -PassThru
    $null = $p.Handle
    $j = Esperar "Bem-vindo ao ES3"
    Fotografar "instalador-1-boas-vindas.png" $j
    Clicar $j "^Avan"
    $null = Esperar "neste computador"
    Fotografar "instalador-2-ja-instalado.png" $j
    Clicar $j "^Avan"
    $null = Esperar "^Termos de uso$"
    Exigir (-not [Tela]::Clicar($j, "^Avan")) "da para continuar sem aceitar os termos"
    Clicar $j "^Li os termos"
    for ($i = 0; $i -lt 20 -and -not [Tela]::Pode($j, "^Avan"); ++$i) { Start-Sleep -Milliseconds 250 }
    Fotografar "instalador-3-termos.png" $j
    Clicar $j "^Avan"
    $null = Esperar "Selecionar Componentes"
    Fotografar "instalador-4-componentes.png" $j
    Clicar $j "^Avan"
    $null = Esperar "^Pronto p"
    Clicar $j "^Instalar$"
    $null = Esperar "ES3 est. instalado"
    Fotografar "instalador-5-pronto.png" $j
    Clicar $j "^Concluir"
    Exigir ($p.WaitForExit(30000)) "o assistente nao fechou"
    Start-Sleep -Seconds 2
    Get-Process notepad* -ErrorAction SilentlyContinue | Where-Object { $_.Id -notin $blocos } | Stop-Process         # as instrucoes, abertas no fim

    Exigir ((VersaoInstalada) -and (VersaoInstalada) -ne "1.0.0") "a versao instalada continua sendo $(VersaoInstalada)"
    Exigir ((Get-FileHash $plugin).Hash -ne $velho) "o plugin nao foi trocado"
    $itens = @(Get-ChildItem (Split-Path $registro) | Where-Object { $_.GetValue("DisplayName") -eq "ES3" })
    Exigir ($itens.Count -eq 1) "ha $($itens.Count) instalacoes do ES3 no Windows"
    Exigir (Test-Path "$presets\Meu som.es3") "os presets do usuario foram apagados"
    "1.0.0 -> $(VersaoInstalada)"
}
Testar "O ES3 fixado na barra de tarefas troca a figura antiga pelo disco" {
    $trocou = EsperarNaBarra { param ($n) $n -lt 50 }
    Fotografar "barra-2-depois.png"
    foreach ($p in $politicas) { Remove-ItemProperty $p LockedStartLayout, StartLayoutFile -ErrorAction SilentlyContinue }
    Exigir $trocou "a barra de tarefas continua mostrando a figura da versao antiga"
}
Testar "Desinstalar pelo proprio instalador, guardando os presets" {
    $p = Start-Process $Instalador -ArgumentList "/LANG=ptbr" -PassThru
    $null = $p.Handle
    $j = Esperar "Bem-vindo ao ES3"
    Clicar $j "^Avan"
    $null = Esperar "neste computador"
    Exigir ([Tela]::MarcarSeguinte($j)) "a lista de opcoes nao apareceu"
    Start-Sleep -Milliseconds 500
    Fotografar "instalador-6-desinstalar.png" $j
    Clicar $j "^Avan"
    Clicar (Esperar "remover completamente") "^(Yes|Sim)$"
    $pergunta = Esperar "Digiwaves que voc. guardou"
    Fotografar "instalador-7-guardar-presets.png" $pergunta
    Clicar $pergunta "^(No|N.o)$"
    Clicar (Esperar "removido com sucesso") "^OK$"
    Exigir ($p.WaitForExit(30000)) "o assistente nao fechou depois da remocao"
    ExigirSemRestos
}
Remove-Item $vizinho, "$presets\Meu som.es3"

# ------------------------------------------------------------------ relatorio JUnit
$xml = [Text.StringBuilder]::new()
$falhas = @($casos | Where-Object falha).Count
$esc = { param ($t) [Security.SecurityElement]::Escape($t) }
[void] $xml.AppendLine("<?xml version=`"1.0`" encoding=`"UTF-8`"?>")
[void] $xml.AppendLine("<testsuites><testsuite name=`"instalador`" tests=`"$($casos.Count)`" failures=`"$falhas`">")
foreach ($c in $casos) {
    $tempo = $c.segundos.ToString("0.000", [Globalization.CultureInfo]::InvariantCulture)
    $corpo = if ($c.falha) { "<failure message=`"$(& $esc $c.falha)`"/>" } else { "" }
    [void] $xml.AppendLine("<testcase classname=`"instalador`" name=`"$(& $esc $c.nome)`" time=`"$tempo`">$corpo</testcase>")
}
[void] $xml.AppendLine("</testsuite></testsuites>")
[IO.File]::WriteAllText("$Saida\instalador.xml", $xml.ToString())
if ($falhas) { throw "$falhas verificacao(oes) falharam" }
