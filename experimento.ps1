param ([string] $Caso)
$ErrorActionPreference = "Stop"
New-Item -ItemType Directory -Force novo/VST3/ES3.vst3/Contents/x86_64-win, novo/Standalone, reports/fotos | Out-Null
$Saida = (Resolve-Path reports).Path
# ---- a variante do instalador
$iss = "installer/ES3.iss"
$t = [IO.File]::ReadAllText((Resolve-Path $iss))
function Trocar ([string] $de, [string] $para) { if (-not $script:t.Contains($de)) { throw "nao achei: $de" }; $script:t = $script:t.Replace($de, $para) }
Trocar "if SHGetFileInfo(Programa(), 0, Dados, SizeOf(Dados), `$4000 {SHGFI_SYSICONINDEX}) <> 0 then SHUpdateImage(Programa(), 0, 0, Dados.Indice);" "if SHGetFileInfo(Programa(), 0, Dados, SizeOf(Dados), `$4000) <> 0 then Log('FIGURA indice ' + IntToStr(Dados.Indice) + ' caminho ' + Programa()) else Log('FIGURA nao achou'); SHUpdateImage(Programa(), 0, 0, Dados.Indice);"
$linhaIe = 'Filename: "{sys}\ie4uinit.exe"; Parameters: "-show"; Flags: runhidden nowait runasoriginaluser skipifdoesntexist'
$chamada = "if CurStep = ssPostInstall then RenovarFigura();"
switch ($Caso) {
    "base"     { }
    "sem-ie"   { Trocar $linhaIe "" }
    "fim"      { Trocar $linhaIe ""; Trocar $chamada "if CurStep = ssDone then RenovarFigura();" }
    "fim-ie"   { Trocar $chamada "if CurStep = ssDone then RenovarFigura();" }
    "saida"    { Trocar $linhaIe ""; Trocar $chamada ""; Trocar "// ---- desinstalar" "procedure DeinitializeSetup(); begin RenovarFigura(); end;`r`n// ---- desinstalar" }
    "espera"   { Trocar $linhaIe ""; Trocar $chamada "if CurStep = ssPostInstall then begin Sleep(4000); RenovarFigura(); end;" }
    "fora"     { Trocar $chamada ""; Trocar $linhaIe "Filename: ""{syswow64}\WindowsPowerShell\v1.0\powershell.exe""; Parameters: ""-NoProfile -ExecutionPolicy Bypass -File $((Resolve-Path avisos.ps1).Path) imagem """"{app}\ES3.exe""""""; Flags: runhidden runasoriginaluser" }
    "so-ie"    { Trocar $chamada "" }
}
[IO.File]::WriteAllText((Resolve-Path $iss), $t)
$base = "https://github.com/Peter-software-music/software-de-m-sica-pta/releases/download/v1.5.0"
Invoke-WebRequest "$base/ES3-1.5.0-Portatil.zip" -OutFile p.zip; Expand-Archive p.zip x
Copy-Item x/ES3.exe novo/Standalone; Copy-Item x/ES3.vst3 novo/VST3/ES3.vst3/Contents/x86_64-win
./tools/empacotar.ps1 -Origem novo -Saida dist | Out-Null
$iscc = @("${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
"Inno: $((Get-Item $iscc).VersionInfo.ProductVersion)"
./tools/montar-anterior.ps1 -Commit c8a19540fbb3dc6e07e320be1728e521a704776f -Compilador $iscc -Saida anterior | Out-Null
$programa = "$env:ProgramFiles\ES3\ES3.exe"
. ./funcoes.ps1
$calado = @("/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART")
"antigo: $(Executar (Get-Item anterior/ES3-1.0.0-Instalador.exe).FullName $calado)"
FixarNaBarra
"apareceu: $(EsperarNaBarra { param ($n) $n -gt 300 } 40)"
Start-Sleep -Seconds 3
"antes: indice $(pwsh -NoProfile -File avisos.ps1 'nenhum' $programa)"
"novo: $(Executar (Get-Item dist/ES3-1.5.3-Instalador.exe).FullName ($calado + "/LOG=$Saida\log.txt"))"
Get-Content "$Saida\log.txt" | Select-String "FIGURA|ie4uinit|powershell|Exit code|exit code" | ForEach-Object { "LOG $Caso $($_.Line)" }
foreach ($i in 1..5) { Start-Sleep -Seconds 4; "RESULTADO $Caso +$(4 * $i) s: $(VermelhoNaBarra)" }
pwsh -NoProfile -File avisos.ps1 "imagem" $programa
Start-Sleep -Seconds 5; "RESULTADO $Caso e depois so a imagem: $(VermelhoNaBarra)"
