param ([string] $Caso)
$ErrorActionPreference = "Stop"
New-Item -ItemType Directory -Force novo/VST3/ES3.vst3/Contents/x86_64-win, novo/Standalone, reports/fotos | Out-Null
$Saida = (Resolve-Path reports).Path
$sistema = (Get-CimInstance Win32_OperatingSystem).Caption -replace '.*(\d{4}).*', '$1'
# ---- o instalador novo sem nenhum aviso
$iss = (Resolve-Path "installer/ES3.iss").Path
$t = [IO.File]::ReadAllText($iss)
function Trocar ([string] $de, [string] $para) { if (-not $script:t.Contains($de)) { throw "nao achei: $de" }; $script:t = $script:t.Replace($de, $para) }
Trocar 'Filename: "{sys}\ie4uinit.exe"; Parameters: "-show"; Flags: runhidden nowait runasoriginaluser skipifdoesntexist' ""
Trocar "if CurStep = ssPostInstall then RenovarFigura();" ""
[IO.File]::WriteAllText($iss, $t)
$base = "https://github.com/Peter-software-music/software-de-m-sica-pta/releases/download/v1.5.0"
Invoke-WebRequest "$base/ES3-1.5.0-Portatil.zip" -OutFile p.zip; Expand-Archive p.zip x
Copy-Item x/ES3.exe novo/Standalone; Copy-Item x/ES3.vst3 novo/VST3/ES3.vst3/Contents/x86_64-win
./tools/empacotar.ps1 -Origem novo -Saida dist | Out-Null
$iscc = @("${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
./tools/montar-anterior.ps1 -Commit c8a19540fbb3dc6e07e320be1728e521a704776f -Compilador $iscc -Saida anterior | Out-Null
$programa = "$env:ProgramFiles\ES3\ES3.exe"; $disco = "$env:ProgramFiles\ES3\ES3.ico"
$pino = "$env:APPDATA\Microsoft\Internet Explorer\Quick Launch\User Pinned\TaskBar\ES3.lnk"
. ./funcoes.ps1
$calado = @("/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART")
"antigo: $(Executar (Get-Item anterior/ES3-1.0.0-Instalador.exe).FullName $calado)"

$so, $passos = $Caso.Split(":")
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
"novo: $(Executar (Get-Item dist/ES3-1.5.3-Instalador.exe).FullName $calado)"
Start-Sleep -Seconds 8
$n = VermelhoNaBarra; "RESULTADO $sistema $Caso | so instalar: $n"
foreach ($p in $passos.Split(",")) {
    if ($p -eq "reinicio") { RecomecarExplorador; Start-Sleep -Seconds 14 }
    else {
        $alvo = if ($p -like "atalho*" -or $p -eq "itempino") { $pino } else { $programa }
        pwsh -NoProfile -File avisos.ps1 ($p -replace "itempino", "item") $alvo $disco
        Start-Sleep -Seconds 6
    }
    $n = VermelhoNaBarra; "RESULTADO $sistema $Caso | $($p): $n"
    if ($n -lt 50) { break }
}
Fotografar "barra-$sistema.png"
./tools/mostrar-fotos.ps1 -Pasta "$Saida/fotos"
