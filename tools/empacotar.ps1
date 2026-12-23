# Monta os arquivos que o usuario baixa: o instalador e o pacote portatil.
#
#   tools\empacotar.ps1 -Origem build\ES3_artefacts\Release -Saida dist
param (
    [string] $Origem = "build/ES3_artefacts/Release",
    [string] $Saida = "dist"
)
$ErrorActionPreference = "Stop"
$raiz = Split-Path $PSScriptRoot
$Origem = (Resolve-Path $Origem).Path
if ((Get-Content "$raiz/CMakeLists.txt" -Raw) -notmatch 'project\(ES3 VERSION ([\d.]+)') { throw "versao nao encontrada em CMakeLists.txt" }
$versao = $Matches[1]
Remove-Item -Recurse -Force $Saida -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force "$Saida/portatil/Licencas" | Out-Null
$Saida = (Resolve-Path $Saida).Path

# ---- pacote portatil: o VST3 em arquivo unico, como o instalador faz
$pasta = "$Saida\portatil"
Copy-Item "$Origem\VST3\ES3.vst3\Contents\x86_64-win\ES3.vst3" "$pasta\ES3.vst3"
Copy-Item "$Origem\Standalone\ES3.exe" $pasta
Copy-Item "$raiz\docs\LEIA-ME.txt", "$raiz\docs\READ-ME.txt", "$raiz\docs\TERMOS-DE-USO.txt", "$raiz\docs\TERMS-OF-USE.txt" $pasta
Copy-Item "$raiz\LICENSE" "$pasta\Licencas\ES3-AGPL-3.0.txt"
Copy-Item "$raiz\docs\LICENCAS.md" "$pasta\Licencas\Componentes.txt"
Copy-Item "$raiz\docs\LICENCAS-DE-TERCEIROS.txt" "$pasta\Licencas"
Copy-Item "$raiz\resources\fonts\LICENCA-*.txt" "$pasta\Licencas"
Compress-Archive "$pasta\*" "$Saida\ES3-$versao-Portatil.zip" -CompressionLevel Optimal

# ---- instalador
$iscc = @("${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) {
    choco install innosetup --yes --no-progress | Out-Host
    $iscc = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
}
$preparo = "$Saida\preparo"
New-Item -ItemType Directory -Force $preparo | Out-Null
# os termos de uso, com o titulo e o nome de cada parte em negrito
foreach ($texto in "TERMOS-DE-USO", "TERMS-OF-USE") { & "$raiz\tools\texto-para-rtf.ps1" "$raiz\docs\$texto.txt" "$preparo\$texto.rtf" }
# o Inno Setup pede as imagens em .bmp
Add-Type -AssemblyName System.Drawing
foreach ($png in Get-ChildItem "$raiz\resources\installer\*.png") {
    $figura = [System.Drawing.Image]::FromFile($png.FullName)
    $figura.Save("$preparo\$($png.BaseName).bmp", [System.Drawing.Imaging.ImageFormat]::Bmp)
    $figura.Dispose()
}
# a traducao que vem com ele escreve "pra" em vez de "para". Latin1 conserva cada byte, seja qual for a codificacao do arquivo
$latin1 = [Text.Encoding]::Latin1
$textos = $latin1.GetString([IO.File]::ReadAllBytes("$(Split-Path $iscc)\Languages\BrazilianPortuguese.isl"))
$textos = $textos -creplace '\bpra\b', 'para' -creplace '\bPra\b', 'Para'
[IO.File]::WriteAllBytes("$preparo\portugues.isl", $latin1.GetBytes($textos))

& $iscc /Qp "/DVersao=$versao" "/DOrigem=$Origem" "/DPreparo=$preparo" "/O$Saida" "$raiz\installer\ES3.iss" | Out-Host
if ($LASTEXITCODE -ne 0) { throw "o Inno Setup falhou com o codigo $LASTEXITCODE" }
Remove-Item -Recurse -Force $preparo

Get-ChildItem $Saida -File | ForEach-Object { "{0,12:N0} bytes  {1}" -f $_.Length, $_.Name }
if ($env:GITHUB_ENV) { "ES3_VERSAO=$versao", "ES3_ISCC=$iscc" | Out-File $env:GITHUB_ENV -Append -Encoding utf8 }
