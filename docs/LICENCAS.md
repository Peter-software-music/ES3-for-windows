# Licenças

## O ES3

O código, os presets de fábrica, os desenhos e as formas de onda do ES3 são próprios e estão sob a
**GNU Affero General Public License, versão 3** (arquivo `LICENSE`). Em resumo:

- qualquer pessoa pode usar, estudar, copiar e modificar o ES3, inclusive em músicas comerciais;
- quem distribuir o ES3, modificado ou não, precisa oferecer também o código-fonte correspondente, sob a mesma licença;
- não há garantia de nenhum tipo.

As músicas feitas com o ES3 pertencem a quem as fez. A licença não se aplica a elas.

O instalador pede o aceite dos **[termos de uso](TERMOS-DE-USO.txt)** ([em inglês](TERMS-OF-USE.txt)). Eles tratam do pacote que os
desenvolvedores distribuem, do nome ES3 e da responsabilidade de cada usuário. Para o código, vale a AGPL.

A AGPL foi escolhida porque é a licença aberta do JUCE, a biblioteca usada para criar o plugin. Para distribuir
uma versão fechada seria preciso contratar a licença comercial do JUCE e rever os itens abaixo.

## O que entra no programa compilado

| Componente | Para que serve | Licença |
|---|---|---|
| JUCE 9.0.7 | janela, ligação com o programa hospedeiro, áudio e MIDI | AGPL-3.0 |
| VST3 SDK 3.8.0 (Steinberg) | formato VST3 | MIT |
| ASIO SDK 2.3 (Steinberg) | drivers ASIO no programa independente | GPL-3.0 (escolhida entre as duas oferecidas) |
| FreeType 2.13.3 | letras do painel ajustadas ao pixel | FreeType License (FTL) |
| HarfBuzz, SheenBidi | desenho de texto | MIT, Apache-2.0 |
| LunaSVG, PlutoVG, libpng, libwebp, jpeglib | imagens (partes do JUCE) | MIT, MIT, libpng, BSD-3, IJG |
| zlib | compressão | Zlib |
| Fontes Saira Condensed e SemiCondensed | textos do painel | SIL OFL 1.1 |
| Fonte Share Tech | visores | SIL OFL 1.1 |
| Fonte Inter | menus, avisos, dicas, manual e páginas | SIL OFL 1.1 |
| Fonte Bitstream Vera | envelope vetorial, Router, o nome *es3* do painel | Bitstream Vera |
| Fontes Fira Sans e K2D | textos dos painéis clássicos RX1 e RFM2 | SIL OFL 1.1 |

Os textos completos estão em `LICENCAS-DE-TERCEIROS.txt` e nos arquivos `LICENCA-*.txt` das fontes. O instalador
copia todos para `C:\Program Files\ES3\Licencas`.

*This software is based in part on the work of the Independent JPEG Group.*

*Portions of this software are copyright © 1996-2024 The FreeType Project (www.freetype.org). All rights reserved.*

Ferramentas usadas só para compilar e testar, que não fazem parte do programa: Catch2 (BSL-1.0), pluginval
(GPL-3.0), Inno Setup, CMake, Ninja e ccache.

## Formatos estudados

A posição dos números dentro dos arquivos `.pst` foi conferida com dois projetos abertos: [logicxkit](https://github.com/phierceweb/logicxkit) (Apache-2.0) e
[wavelength](https://github.com/austinginder/wavelength) (MIT). Nenhum código deles foi copiado.

## Marcas

O ES3 é um projeto independente, sem vínculo com a Apple, a Steinberg ou a Image-Line. *ES2* e *Logic Pro* são
marcas da Apple Inc. *VST* e *ASIO* são marcas da Steinberg Media Technologies GmbH. *FL Studio* é marca da
Image-Line. Elas aparecem apenas para indicar compatibilidade ou referência.

## O que não está no projeto

- Nenhum código, preset, amostra, imagem ou forma de onda da Apple. As **Digiwaves do ES2** também ficam de fora, mesmo que circulem na internet:
  distribuí-las exigiria autorização dela. O ES3 lê, no computador do usuário, os arquivos que ele já possui ([DIGIWAVES.md](DIGIWAVES.md)).
- Nenhum trecho das gravações usadas como referência de análise. Elas não estão no repositório nem no programa.
- Nenhum preset `.pst` de terceiros. O conversor de `.pst` abre apenas arquivos que o
  próprio usuário já possui. Presets públicos foram lidos só para entender o formato; nenhum foi copiado para o projeto.

## Repositório público ou privado

O ES3 funciona da mesma forma nos dois casos. As diferenças são:

- **Público:** qualquer pessoa vê e copia o código, e cópias feitas não podem ser desfeitas. O download na página
  *Releases* dispensa conta no GitHub, e o tempo de compilação no GitHub é gratuito. Nas skins Clássica e Escura, a
  aparência lembra a do ES2 e a de outros cinco sintetizadores da Apple, refeita por código; o risco de ela questionar isso
  existe e é maior com o projeto público. A skin Moderna tem desenho próprio.
- **Privado:** só quem tem acesso vê o código e baixa os arquivos. Se você entregar o programa a alguém, essa pessoa
  continua tendo direito ao código-fonte: basta enviar junto o ZIP do projeto.

Este texto é informativo e não substitui orientação jurídica.
