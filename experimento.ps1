param ([string] $Caso)
$ErrorActionPreference = "Stop"
New-Item -ItemType Directory -Force novo/VST3/ES3.vst3/Contents/x86_64-win, novo/Standalone, reports/fotos | Out-Null
$Saida = (Resolve-Path reports).Path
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
Start-Sleep -Seconds 3
"novo: $(Executar (Get-Item dist/ES3-1.5.3-Instalador.exe).FullName $calado)"
Start-Sleep -Seconds 4
"RESULTADO $Caso depois do instalador: $(VermelhoNaBarra)"
$pino = "$env:APPDATA\Microsoft\Internet Explorer\Quick Launch\User Pinned\TaskBar\ES3.lnk"
$menu = "$env:ProgramData\Microsoft\Windows\Start Menu\Programs\ES3.lnk"
"pino existe: $(Test-Path $pino)"
$ps32 = "$env:windir\SysWOW64\WindowsPowerShell\v1.0\powershell.exe"
switch ($Caso) {
    "nada"       { }
    "tudo64"     { pwsh -NoProfile -File avisos.ps1 "imagem,item,geral" $programa }
    "tudo32"     { & $ps32 -NoProfile -ExecutionPolicy Bypass -File avisos.ps1 "imagem,item,geral" $programa }
    "geral"      { pwsh -NoProfile -File avisos.ps1 "geral" $programa }
    "imagem"     { pwsh -NoProfile -File avisos.ps1 "imagem" $programa }
    "item"       { pwsh -NoProfile -File avisos.ps1 "item" $programa }
    "pino"       { pwsh -NoProfile -File avisos.ps1 "item" $pino; pwsh -NoProfile -File avisos.ps1 "item" $menu }
    "toque"      { (Get-Item $pino).LastWriteTime = Get-Date }
    "abre"       { $p = Start-Process $programa -PassThru; Start-Sleep -Seconds 6; "RESULTADO $Caso aberto: $(VermelhoNaBarra)"; $p.Kill() }
}
foreach ($i in 1..6) { Start-Sleep -Seconds 4; "RESULTADO $Caso +$(4 * $i) s: $(VermelhoNaBarra)" }
pwsh -NoProfile -File avisos.ps1 "imagem,item,geral" $programa
Start-Sleep -Seconds 5; "RESULTADO $Caso e depois tudo64: $(VermelhoNaBarra)"
RecomecarExplorador; Start-Sleep -Seconds 12
"RESULTADO $Caso e depois de reiniciar o Explorador: $(VermelhoNaBarra)"
