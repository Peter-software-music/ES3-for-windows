# Experimento: o teste de instalacao de verdade, com os binarios da 1.5.0 dentro do instalador novo
$ErrorActionPreference = "Stop"
New-Item -ItemType Directory -Force novo/VST3/ES3.vst3/Contents/x86_64-win, novo/Standalone | Out-Null
$base = "https://github.com/Peter-software-music/software-de-m-sica-pta/releases/download/v1.5.0"
Invoke-WebRequest "$base/ES3-1.5.0-Portatil.zip" -OutFile p.zip; Expand-Archive p.zip x
Copy-Item x/ES3.exe novo/Standalone; Copy-Item x/ES3.vst3 novo/VST3/ES3.vst3/Contents/x86_64-win
./tools/empacotar.ps1 -Origem novo -Saida dist
$iscc = @("${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
./tools/montar-anterior.ps1 -Commit c8a19540fbb3dc6e07e320be1728e521a704776f -Compilador $iscc -Saida anterior
./tools/testar-windows.ps1 -Instalador (Get-Item dist/ES3-1.5.3-Instalador.exe).FullName -Anterior anterior/ES3-1.0.0-Instalador.exe -Hospedeiro "$env:windir\System32\hostname.exe" -Saida reports
