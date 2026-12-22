"""Reune em docs/LICENCAS-DE-TERCEIROS.txt as licencas dos componentes que entram no ES3 compilado.

    python tools/licencas.py <pasta do JUCE> <pasta do FreeType> <arquivo com o texto da GPL 3>

Execute de novo sempre que a versao do JUCE ou do FreeType mudar.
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
    juce, freetype, gpl = (pathlib.Path(a) for a in sys.argv[1:4])
    pacotes = {p["name"]: p for p in json.loads((juce / "JUCE.spdx.json").read_text(encoding="utf-8"))["packages"]}
    linha = "=" * 100
    partes = [f"""LICENCAS DE TERCEIROS

O ES3 usa o JUCE {pacotes["JUCE"]["versionInfo"]} (https://juce.com), Copyright (c) Raw Material Software Limited, sob a GNU AGPL versao 3.
O texto da AGPL esta no arquivo de licenca do proprio ES3.

O ES3 usa tambem o FreeType, e o JUCE inclui os demais componentes abaixo. Todos fazem parte do ES3 compilado, e cada um segue a
sua licenca.
Arquivo gerado por tools/licencas.py."""]
    cabecalho = (freetype / "include/freetype/freetype.h").read_text(encoding="utf-8")
    versao = ".".join(re.search(rf"#define FREETYPE_{n}\s+(\d+)", cabecalho).group(1) for n in ("MAJOR", "MINOR", "PATCH"))
    ftl = (freetype / "docs/FTL.TXT").read_text(encoding="utf-8", errors="replace").strip()
    partes.append(f"{linha}\nFreeType {versao} (letras do painel ajustadas ao pixel) - FTL\n{linha}\n\n"
                  "Portions of this software are copyright (c) 1996-2024 The FreeType Project (www.freetype.org). All rights reserved.\n\n" + ftl)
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
