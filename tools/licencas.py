"""Reune em docs/LICENCAS-DE-TERCEIROS.txt as licencas dos componentes que entram no ES3 compilado.

    python tools/licencas.py <pasta do JUCE> <arquivo com o texto da GPL 3>

Execute de novo sempre que a versao do JUCE mudar.
"""
import json
import pathlib
import re
import sys

COMPONENTES = [  # nome no inventario do JUCE, para que serve, arquivo da licenca dentro de modules/
    ("VST3 SDK", "formato de plugin VST3", "juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt"),
    ("ASIO SDK", "drivers de audio ASIO no programa independente", "juce_audio_devices/native/asio/LICENSE.txt"),
    ("HarfBuzz", "desenho de texto", "juce_graphics/fonts/harfbuzz/COPYING"),
    ("SheenBidi", "direcao de texto", "juce_graphics/unicode/sheenbidi/LICENSE"),
    ("LunaSVG", "desenhos vetoriais", "juce_graphics/drawables/lunasvg/LICENSE"),
    ("PlutoVG", "desenhos vetoriais", "juce_graphics/drawables/lunasvg/plutovg/LICENSE"),
    ("libpng", "imagens PNG", "juce_graphics/image_formats/pnglib/LICENSE"),
    ("libwebp", "imagens WebP", "juce_graphics/image_formats/libwebp/COPYING"),
    ("jpeglib", "imagens JPEG", None),
    ("zlib", "compressao", "juce_core/zip/zlib/LICENSE"),
]


def main():
    juce, gpl = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
    pacotes = {p["name"]: p for p in json.loads((juce / "JUCE.spdx.json").read_text(encoding="utf-8"))["packages"]}
    linha = "=" * 100
    partes = [f"""LICENCAS DE TERCEIROS

O ES3 usa o JUCE {pacotes["JUCE"]["versionInfo"]} (https://juce.com), Copyright (c) Raw Material Software Limited, sob a GNU AGPL versao 3.
O texto da AGPL esta no arquivo de licenca do proprio ES3.

O JUCE inclui os componentes abaixo, que tambem fazem parte do ES3 compilado. Cada um segue a sua licenca.
Arquivo gerado por tools/licencas.py."""]
    for nome, uso, arquivo in COMPONENTES:
        p = pacotes[nome]
        if arquivo:
            texto = (juce / "modules" / arquivo).read_text(encoding="utf-8", errors="replace")
        else:
            texto = (juce / "modules/juce_graphics/image_formats/jpglib/README").read_text(encoding="utf-8", errors="replace")
            texto = "This software is based in part on the work of the Independent JPEG Group.\n\n" + re.search(r"LEGAL ISSUES\n=+\n(.*?)\nREFERENCES\n=+", texto, re.S).group(1)
        partes.append(f"{linha}\n{nome} {p['versionInfo']} ({uso}) - {p['licenseDeclared']}\n{linha}\n\n{texto.strip()}")
    partes.append(f"{linha}\nGNU General Public License, versao 3 (licenca escolhida para o ASIO SDK)\n{linha}\n\n{gpl.read_text(encoding='utf-8').strip()}")
    saida = pathlib.Path(__file__).resolve().parent.parent / "docs" / "LICENCAS-DE-TERCEIROS.txt"
    saida.write_text("\n\n\n".join(partes) + "\n", encoding="utf-8")
    print(saida, saida.stat().st_size, "bytes")


if __name__ == "__main__":
    main()
