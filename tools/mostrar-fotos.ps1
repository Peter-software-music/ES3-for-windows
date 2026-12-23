# Escreve no registro da execucao as fotos tiradas no Windows, como texto (base64 de um JPEG), para conferir o resultado
# sem baixar o pacote.
param ([Parameter (Mandatory)] [string] $Pasta)
if (-not (Test-Path $Pasta)) { "nenhuma foto foi tirada"; exit 0 }
Add-Type -AssemblyName System.Drawing
$jpeg = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq "image/jpeg"
$opcoes = [System.Drawing.Imaging.EncoderParameters]::new(1)
$opcoes.Param[0] = [System.Drawing.Imaging.EncoderParameter]::new([System.Drawing.Imaging.Encoder]::Quality, [long] 78)
foreach ($f in Get-ChildItem $Pasta -Filter *.png | Where-Object Name -match "^(instalador|programa|barra|vst3|erro|referencia-100|escura-100)") {
    $memoria = [IO.MemoryStream]::new()
    $foto = [System.Drawing.Image]::FromFile($f.FullName)
    $foto.Save($memoria, $jpeg, $opcoes)
    $foto.Dispose()
    $texto = [Convert]::ToBase64String($memoria.ToArray())
    for ($i = 0; $i -lt $texto.Length; $i += 4000) { "FOTO|$($f.BaseName)|$($texto.Substring($i, [Math]::Min(4000, $texto.Length - $i)))" }
}
