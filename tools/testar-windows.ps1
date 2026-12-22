# Testa no Windows o que o usuario vai receber: o instalador, o programa independente e a remocao.
# Cada verificacao vira um caso em um arquivo JUnit; nada aqui e escrito a mao.
#
#   tools\testar-windows.ps1 -Instalador dist\ES3-1.0.0-Instalador.exe -Hospedeiro build\...\es3_host_test.exe -Saida reports
param (
    [Parameter (Mandatory)] [string] $Instalador,
    [Parameter (Mandatory)] [string] $Hospedeiro,
    [string] $Saida = "reports"
)
$ErrorActionPreference = "Stop"
$Instalador = (Resolve-Path $Instalador).Path
$Hospedeiro = (Resolve-Path $Hospedeiro).Path
New-Item -ItemType Directory -Force $Saida, "$Saida/fotos" | Out-Null
$Saida = (Resolve-Path $Saida).Path

$plugin    = "$env:ProgramFiles\Common Files\VST3\ES3.vst3"
$programa  = "$env:ProgramFiles\ES3\ES3.exe"
$atalho    = "$env:ProgramData\Microsoft\Windows\Start Menu\Programs\ES3.lnk"
$ajustes   = "$env:APPDATA\ES3\ES3.settings"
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
function Fotografar ([string] $nome) {
    Add-Type -AssemblyName System.Windows.Forms, System.Drawing
    $tela = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $foto = [System.Drawing.Bitmap]::new($tela.Width, $tela.Height)
    $g = [System.Drawing.Graphics]::FromImage($foto)
    $g.CopyFromScreen($tela.Location, [System.Drawing.Point]::Empty, $tela.Size)
    $foto.Save("$Saida\fotos\$nome", [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose(); $foto.Dispose()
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
    Exigir (Test-Path "$env:ProgramFiles\ES3\LEIA-ME.txt") "faltaram as instrucoes"
    Exigir (Test-Path "$env:ProgramFiles\ES3\Licencas\ES3-AGPL-3.0.txt") "faltaram as licencas"
    "{0:N0} bytes  {1}" -f (Get-Item $plugin).Length, $plugin
    "{0:N0} bytes  {1}" -f (Get-Item $programa).Length, $programa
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
    Fotografar "programa-independente.png"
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
    $codigo = Instalar "atualizacao.log"
    Exigir ($codigo -eq 0) "o instalador terminou com o codigo $codigo"
    Exigir (Test-Path $plugin -PathType Leaf) "o plugin sumiu"
}

# ------------------------------------------------------------------ remover
Testar "Desinstalar sem deixar restos e sem tocar no que nao e do ES3" {
    New-Item -ItemType Directory -Force (Split-Path $ajustes) | Out-Null
    if (-not (Test-Path $ajustes)) { Set-Content $ajustes "teste" }
    $codigo = Executar "$env:ProgramFiles\ES3\unins000.exe" @("/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART")
    Exigir ($codigo -eq 0) "o desinstalador terminou com o codigo $codigo"
    for ($i = 0; $i -lt 20 -and (Test-Path "$env:ProgramFiles\ES3"); ++$i) { Start-Sleep -Milliseconds 500 }
    foreach ($resto in $plugin, "$env:ProgramFiles\ES3", $atalho, $registro, (Split-Path $ajustes)) { Exigir (-not (Test-Path $resto)) "restou $resto" }
    Exigir ((Get-FileHash $vizinho).Hash -eq $antes) "o arquivo de outro fabricante foi alterado"
    Exigir (Test-Path "$presets\Meu som.es3") "os presets do usuario foram apagados"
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
