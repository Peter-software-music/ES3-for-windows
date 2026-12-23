# Passa um texto de docs\ para .rtf, o formato da pagina de termos do instalador: a primeira linha e os titulos numerados ficam em negrito.
#
#   tools\texto-para-rtf.ps1 docs\TERMOS-DE-USO.txt dist\preparo\TERMOS-DE-USO.rtf
param (
    [Parameter (Mandatory)] [string] $Origem,
    [Parameter (Mandatory)] [string] $Destino
)
$ErrorActionPreference = "Stop"
$partes = @('{\rtf1\ansi\deff0{\fonttbl{\f0\fswiss Segoe UI;}}\uc1')
$primeira = $true
foreach ($linha in Get-Content $Origem -Encoding utf8) {
    if (-not $linha.Trim()) { continue }
    # letras fora do ASCII viram \u<numero>?, e os sinais do proprio formato ganham uma barra
    $texto = [regex]::Replace($linha, '[\\{}]|[^\x20-\x7e]', { param ($c) if ($c.Value -match '[\\{}]') { "\$($c.Value)" } else { "\u$([int] [char] $c.Value)?" } })
    $partes += if ($primeira) { "\pard\sa60\f0\fs22\b $texto\b0\par" } elseif ($linha -match '^\d+\. ') { "\pard\sb140\sa30\fs18\b $texto\b0\par" } else { "\pard\sa50\fs18 $texto\par" }
    $primeira = $false
}
[IO.File]::WriteAllText($Destino, ($partes -join "`r`n") + "`r`n}", [Text.Encoding]::ASCII)
