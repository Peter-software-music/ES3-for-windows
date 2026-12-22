# Arquitetura

O ES3 tem duas camadas. O **motor** (`es3_core`) é uma biblioteca em C++20 puro, que não conhece o JUCE nem a
interface. O **plugin** usa o JUCE para falar com o programa hospedeiro, desenhar a janela e guardar o estado.

```
src/params      tabela única de parâmetros: IDs, faixas, textos e conversões
src/dsp         motor de áudio: vozes, osciladores, filtros, envelopes, LFOs, vetor e efeitos
src/presets     presets em texto (.es3), leitor de .pst, conversor do ES2 e o botão RND
src/plugin      processador JUCE, estado do projeto, MIDI e lista de presets
src/ui          interface desenhada por código, sem imagens
resources       banco de presets de fábrica, fontes e ícone
tests           testes do motor, do plugin, da interface e do VST3 pronto em um hospedeiro
installer       instalador do Windows (Inno Setup)
tools           empacotamento, teste de instalação e relatório (PowerShell e Python)
cmake           dependências fixadas, opções do compilador e alvo do plugin
```

## Caminho do som

```
MIDI -> Engine -> até 32 vozes (+16 em desvanecimento) -> soma -> Distortion -> Chorus/Flanger/Phaser -> Volume
                    |
                    +-- osciladores 1-3 -> triângulo de mistura -> Drive e filtros 1/2 -> Sine Level -> ENV 3
```

Cada voz calcula a modulação a cada **16 amostras** (`kTick`) e interpola até o próximo cálculo. A grade de 16 é
contada desde o início, e não por bloco: o resultado é idêntico, bit a bit, para qualquer tamanho de bloco do host.

## Quem pode mexer em quê

| Thread | Faz | Não faz |
|---|---|---|
| Áudio | lê os parâmetros, processa notas e som | alocar memória, travar, abrir arquivos |
| Interface | muda parâmetros, carrega e salva presets | tocar no motor diretamente |
| Host | automação e estado | — |

Os parâmetros são números atômicos. No começo de cada bloco o áudio copia todos para um `Patch`, uma tabela simples,
e só usa essa cópia. Enquanto um preset está sendo carregado, uma marca (`loadingPatch`) mantém a cópia anterior, para
que o motor nunca veja um preset pela metade. Um teste conta as alocações de memória do thread de áudio e exige zero.

## A tabela de parâmetros

`src/params/Parameters.cpp` é a única fonte de verdade: a interface, a automação, os presets, o RND, os testes e o
documento [PARAMETROS.md](PARAMETROS.md) saem dela. Para acrescentar um parâmetro:

1. acrescente o índice no `enum` de `Parameters.h` e a linha correspondente em `Parameters.cpp`;
2. use o valor no motor (`s[P::NomeDoParametro]`);
3. acrescente o ID em `tests/data/parameter_ids.txt` e gere `docs/PARAMETROS.md` de novo com `es3_parameter_doc`.

Depois da primeira versão publicada, um ID ou uma faixa existente **não pode mudar**, porque projetos salvos dependem
deles. Há um teste que acusa isso.

## Estado do projeto

O host recebe um XML (`ES3`, versão 1) com os parâmetros por ID, o nome e os dados do preset — inclusive chaves que esta
versão não conhece, que são mantidas — e o estado da janela (tamanho e página). Parâmetros ausentes ficam no valor padrão.

## Por onde começar a ler

| Quero entender | Arquivo |
|---|---|
| notas, roubo de vozes, unison, controladores | `src/dsp/Engine.cpp` |
| uma nota do começo ao fim, modulação | `src/dsp/Voice.cpp` |
| formas de onda e aliasing | `src/dsp/Oscillators.cpp`, `src/dsp/BandLimited.cpp` |
| filtros | `src/dsp/Filters.h` |
| conversão de presets do ES2 | `src/presets/Es2Import.cpp` |
| um controle da tela | `src/ui/Controls.cpp` |

Os comentários do código estão em português. Os documentos por assunto estão nesta pasta; o ponto de partida é o
[README](../README.md).
