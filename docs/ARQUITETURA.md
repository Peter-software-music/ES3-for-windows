# Arquitetura

O ES3 tem duas camadas. O **motor** (`es3_core`) é uma biblioteca em C++20 puro, que não conhece o JUCE nem a
interface. O **plugin** usa o JUCE para falar com o programa hospedeiro, desenhar a janela e guardar o estado.

```
src/params      tabela única de parâmetros: IDs, faixas, textos e conversões; os dois idiomas
src/dsp         motor de áudio: vozes, osciladores, filtros, envelopes, LFOs, vetor e efeitos; leitor de ondas
src/presets     presets em texto (.es3), leitor e gravador de .pst, conversores do ES2 e dos outros sintetizadores e o botão RND
src/plugin      processador JUCE, estado do projeto, MIDI, bibliotecas de presets e de Digiwaves, preferências, aviso de versão
src/ui          interface desenhada por código, sem imagens; o manual
src/standalone  programa independente: a janela, a página de áudio e MIDI e os modos de som
resources       banco de presets de fábrica, fontes, ícone e imagens do instalador
tests           testes do motor, do plugin, da interface e do VST3 pronto em um hospedeiro
installer       instalador do Windows (Inno Setup)
tools           empacotamento, termos de uso em RTF, teste de instalação e relatório (PowerShell e Python)
cmake           dependências fixadas, opções do compilador e alvo do plugin
```

## Caminho do som

```
MIDI -> Engine (macros) -> até 32 vozes (+16 em desvanecimento) -> soma -> Distortion -> Chorus/Flanger/Phaser -> Volume
                    |
                    +-- osciladores 1-3 -> triângulo de mistura -> Drive e filtros 1/2 -> Sine Level -> ENV 3
```

Cada voz calcula a modulação a cada **16 amostras** (32 em Draft, 8 em HQ) e interpola até o próximo cálculo. A grade é contada desde o
início, e não por bloco: o resultado é idêntico, bit a bit, para qualquer tamanho de bloco do host. Os filtros processam quatro vozes por
vez (`Simd.h`).

## Quem pode mexer em quê

| Thread | Faz | Não faz |
|---|---|---|
| Áudio | lê os parâmetros, processa notas e som | alocar memória, travar, abrir arquivos |
| Interface | muda parâmetros, carrega e salva presets | tocar no motor diretamente |
| Host | automação e estado | — |

Os parâmetros são números atômicos. No começo de cada bloco o áudio copia todos para um `Patch`, uma tabela simples,
e só usa essa cópia. Enquanto um preset está sendo carregado, uma marca (`loadingPatch`) mantém a cópia anterior, para
que o motor nunca veja um preset pela metade. Um teste conta as alocações de memória do thread de áudio e exige zero.

As **Digiwaves e ondas básicas importadas** passam ao áudio por ponteiros atômicos (`BankHandover.h`). O banco antigo só é liberado, pela interface, depois
que o áudio com certeza deixou de usá-lo.

## As pastas do usuário

`Documentos\ES3` é a fonte de verdade dos presets e das Digiwaves; o ES3 não guarda um catálogo à parte. Com uma janela aberta, um vigia
(`UserFolder`) compara um resumo da pasta a cada dois segundos e avisa as bibliotecas (`PresetManager` e `DigiwaveLibrary`) quando algo
muda. Pastas e ZIPs entram pelo mesmo caminho (`ImportSource`), que ignora arquivos ocultos e nomes perigosos.

Os presets de fábrica e as Digiwaves nativas são gravados ali na primeira abertura. A lista do que já foi entregue, com um resumo de cada arquivo, fica na mesma pasta
(`Presets de fabrica.txt` e `Digiwaves de fabrica.txt`). É ela que mostra o que ninguém mexeu e impede que algo apagado, movido ou renomeado apareça de novo. Até a 1.5.4 ela
ficava em `%APPDATA%\ES3`, e desinstalar a apagava: na instalação seguinte, as pastas de fábrica voltavam.

## A tela

- O painel tem 700 × 514 unidades e é desenhado por código em qualquer tamanho. O que não se move fica guardado em uma imagem com
  **exatamente os pixels da tela** (`StillLayer`), copiada sem redimensionar.
- As letras são ajustadas à grade de pixels pelo FreeType (`Glyphs`). Trilhos, molduras e botões usam a mesma grade (`Pixels`).
- As cores vêm de uma paleta por skin (`Theme`). A skin Moderna tem também um desenho próprio (`Modern`), com cada controle no mesmo lugar.
- As telas dos outros cinco sintetizadores (`Faces`) têm dois desenhos: o dos originais (`Replicas`), nas skins Clássica e Escura, e o próprio do ES3, na Moderna.
- Menus, avisos e dicas têm os textos em dois idiomas, escritos com `say ("pt", "en")`.
- O que os menus e botões fazem está em `Commands`, separado do desenho.
- Menus, dicas, valores, avisos e páginas usam a fonte Inter e o desenho de `Look` e `Dialog`. O texto do manual está em `HelpText`, e as explicações
  dos parâmetros são as mesmas das dicas.

## O programa independente

`src/standalone` troca a janela pronta do JUCE por uma do ES3. `AudioModes` acrescenta ao modo comum do Windows as taxas e os tamanhos de buffer que o
JUCE não lista: o Windows converte a taxa, e uma thread própria prepara o som com antecedência para os tamanhos maiores. Em uma versão nova, `App.cpp`
avisa o Windows de que o ícone mudou, porque a barra de tarefas guarda a figura pelo caminho do arquivo.

## A tabela de parâmetros

`src/params/Parameters.cpp` é a única fonte de verdade: a interface, a automação, os presets, o RND, os testes e o
documento [PARAMETROS.md](PARAMETROS.md) saem dela. Para acrescentar um parâmetro:

1. acrescente o índice no `enum` de `Parameters.h` e a linha correspondente em `Parameters.cpp`;
2. use o valor no motor (`s[P::NomeDoParametro]`);
3. acrescente o ID em `tests/data/parameter_ids.txt` e gere `docs/PARAMETROS.md` de novo com `es3_parameter_doc`.

Depois da primeira versão publicada, um ID ou uma faixa existente **não pode mudar**, porque projetos salvos dependem
deles. Há um teste que acusa isso. Um parâmetro que perde a função fica na tabela com `retired`: preso no valor padrão e sem automação.

## Estado do projeto

O host recebe um XML (`ES3`, versão 5) com os parâmetros por ID, o nome e os dados do preset — inclusive chaves que esta
versão não conhece, que são mantidas —, os nomes das Digiwaves importadas, a qualidade e o estado da janela. Parâmetros ausentes ficam no
valor padrão. Projetos da versão 1.0.0 (XML versão 1) abrem inteiros; o Aliasing deles é convertido para a escala nova. Até a versão 2, um parâmetro
ausente do triângulo de mistura vale o canto do oscilador 1, o padrão daquela época. Até a versão 3, e nos projetos da 1.5.4 à 1.5.6 com `sound_character` em 1, os
botões Cut estão na escala da 1.5.3 e são convertidos. Até a versão 4, um Aliasing ausente vale 50%.

As preferências (idioma, skin, barra, dicas, mouse) valem para todos os projetos e ficam em `%APPDATA%\ES3\Preferencias.xml`.

## Por onde começar a ler

| Quero entender | Arquivo |
|---|---|
| notas, roubo de vozes, unison, controladores | `src/dsp/Engine.cpp` |
| uma nota do começo ao fim, modulação | `src/dsp/Voice.cpp` |
| formas de onda e aliasing | `src/dsp/Oscillators.cpp`, `src/dsp/BandLimited.cpp` |
| filtros, o *shelf* e as bandas da ressonância | `src/dsp/Filters.h`, `src/dsp/Filters.cpp` |
| macros | `src/params/Macros.cpp` |
| conversão de presets do ES2 | `src/presets/Es2Import.cpp` |
| conversão dos presets RX1, RXM, RXP, RXE e RFM2, e os painéis deles | `src/presets/Family.cpp`, `src/ui/Faces.cpp`, `src/ui/Replicas.cpp` |
| Digiwaves e ondas básicas importadas | `src/dsp/DigiwaveImport.cpp`, `src/dsp/BasicWaves.cpp`, `src/plugin/DigiwaveLibrary.cpp` |
| um controle da tela | `src/ui/Controls.cpp` |
| o giro dos filtros | `src/ui/FilterDisc.cpp` |
| cores das skins; o desenho da Moderna | `src/ui/Theme.cpp`, `src/ui/Modern.cpp` |
| textos das dicas, do manual e da lista de mudanças | `src/ui/Tips.cpp`, `src/ui/HelpText.cpp`, `src/ui/Changes.cpp` |
| aviso de versão nova | `src/plugin/UpdateNotice.cpp` |
| relato de problemas | `src/ui/Report.cpp`, `src/plugin/Machine.cpp` |
| janela e som do programa independente | `src/standalone/Window.cpp`, `src/standalone/AudioModes.cpp` |

Os comentários do código estão em português. Os documentos por assunto estão nesta pasta; o ponto de partida é o
[README](../README.md).
