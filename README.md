# ES3

Sintetizador para Windows que recria, do zero, o comportamento e o visual do **ES2** clássico do Logic Pro: três osciladores, dois filtros,
matriz de modulação, síntese vetorial e os efeitos da época. Vem como plugin **VST3 de 64 bits**, para o FL Studio e outros programas, e como
**programa independente**.

![Painel do ES3](docs/imagens/painel.png)

## Baixar e instalar

1. Abra a **[versão mais recente](https://github.com/gibranssauro/Software-de-M-sica-PtA/releases/latest)**.
2. Em *Assets*, baixe **ES3-1.0.0-Instalador.exe** e execute.
3. No FL Studio: *Options* > *Manage plugins* > *Find installed plugins*.

O passo a passo completo, com a solução dos problemas mais comuns, está em **[Instalação](docs/INSTALACAO.md)**.

## O que ele tem

- 3 osciladores com ondas clássicas, FM, sync, ring, ruído e 100 ondas digitais próprias
- 2 filtros em série ou paralelo, com Drive, FM e oscilação própria
- 10 ligações de modulação, com as fontes e os destinos do ES2
- envelope vetorial de até 16 pontos, 3 envelopes e 2 LFOs
- Distortion e Chorus, Flanger ou Phaser
- 83 presets próprios e **conversão de presets originais do ES2 (`.pst`)**
- janela de 75% a 300%, em português

## O que ele não é

É um projeto independente, sem código, amostras, imagens nem presets da Apple, e sem vínculo com ela. Ele se aproxima do ES2 até onde a
informação pública permite, mas **não é uma cópia exata**. O que foi conferido e o que foi escolhido está em
**[Limitações](docs/LIMITACOES.md)**. Ele passou em testes automáticos no Windows, mas ainda não foi testado dentro do FL Studio
([detalhes](docs/TESTES.md)).

## Documentação

| Para usar | Sobre o som | Para desenvolver |
|---|---|---|
| [Instalação](docs/INSTALACAO.md) | [Motor de áudio](docs/MOTOR-DE-AUDIO.md) | [Arquitetura](docs/ARQUITETURA.md) |
| [Interface](docs/INTERFACE.md) | [Osciladores](docs/OSCILADORES.md) | [Compilação](docs/COMPILACAO.md) |
| [Presets](docs/PRESETS.md) | [Filtros](docs/FILTROS.md) | [Testes](docs/TESTES.md) |
| [Limitações](docs/LIMITACOES.md) | [Envelopes](docs/ENVELOPES.md) e [LFOs](docs/LFOS.md) | [Parâmetros](docs/PARAMETROS.md) |
| | [Router](docs/ROUTER.md) e [Vetor](docs/VETOR.md) | [Licenças](docs/LICENCAS.md) |
| | [Efeitos](docs/EFEITOS.md) | [Análise das gravações](docs/ANALISE-DAS-GRAVACOES.md) |

## Licença

Código aberto sob a [GNU AGPL v3](LICENSE). As músicas feitas com o ES3 são de quem as fez.
*ES2* e *Logic Pro* são marcas da Apple Inc., citadas apenas como referência.
