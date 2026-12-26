# ES3

Sintetizador gratuito para Windows que recria, do zero, o comportamento e o visual do **ES2** clássico do Logic Pro: três osciladores, dois
filtros, matriz de modulação, síntese vetorial e os efeitos da época. Vem como plugin **VST3 de 64 bits**, para o FL Studio e outros
programas, e como **programa independente**.

![Painel do ES3](docs/imagens/painel.png)

## Baixar e instalar

1. Abra a **[versão mais recente](https://github.com/Peter-software-music/ES3-for-windows/releases/latest)**.
2. Em *Assets*, baixe o arquivo que termina em **-Instalador.exe** e execute. Se já houver um ES3 no computador, ele é atualizado.
3. No FL Studio: *Options* > *Manage plugins* > *Find installed plugins*.

O passo a passo completo, com a solução dos problemas mais comuns, está em **[Instalação](docs/INSTALACAO.md)**.
O que mudou em cada versão está em **[Novidades](docs/NOVIDADES.md)**.

## O que ele tem

**Som**

- 3 osciladores com ondas clássicas, FM, sync, ring, ruído e 100 ondas digitais próprias
- 2 filtros em série ou paralelo, com Drive, FM e oscilação própria; com o corte aberto, a ressonância vira um realce de agudos
- 9 macros, que mudam vários parâmetros de uma vez
- 10 ligações de modulação, com as fontes e os destinos do ES2
- envelope vetorial de até 16 pontos, 3 envelopes e 2 LFOs
- Distortion e Chorus, Flanger ou Phaser
- qualidade Draft, Default ou HQ, e aliasing ajustável, do mais limpo ao mais áspero

**Presets e ondas**

- 125 presets próprios, em duas pastas: uma mostra cada recurso, a outra traz sons para pop, eurodance e trance
- **abre, converte e salva presets do ES2 (`.pst`)**, um a um, em pastas ou em ZIP
- **abre também os de mais cinco sintetizadores do Logic**, que aqui se chamam RX1, RXM, RXP, RXE e RFM2. Cada um tem o seu painel, que serve também para criar
  presets novos, e a semelhança é estimada entre 82% e 85% ([detalhes](docs/PRESETS.md#presets-rx1-rxm-rxp-rxe-e-rfm2))
- **importa as Digiwaves do ES2** que você tiver, e os `.pst` passam a usar a onda certa ([como](docs/DIGIWAVES.md))
- troca até as ondas básicas dos osciladores pelas suas
- presets e ondas, também os de fábrica, organizados pelo Explorador do Windows. Uma atualização não mexe na sua organização
- soundbanks: coleções de presets em um arquivo só

**Tela**

- nítida de 75% a 300%, toda desenhada por código
- skins clássica, escura e moderna, e barra superior clássica ou moderna
- filtros que giram e osciladores que se fecham, como no original
- desfazer e refazer, dicas ao parar o mouse e um manual completo, em português ou inglês
- aviso quando há uma versão nova, também com o ES3 já aberto
- página para **relatar um problema** pelo GitHub ([como](docs/INTERFACE.md#relatar-um-problema))

![Skin moderna](docs/imagens/painel-moderno.png)

![Skin escura com a barra superior moderna](docs/imagens/painel-escuro.png)

## O que ele não é

É um projeto independente e sem fins lucrativos, sem código, amostras, imagens nem presets da Apple, e sem vínculo com ela. Ele se aproxima
do ES2 até onde a informação pública permite, mas **não é uma cópia exata**. O que foi conferido e o que foi escolhido está em
**[Limitações](docs/LIMITACOES.md)**.

Cada versão passa por testes automáticos no Windows. A 1.0.0 também foi testada dentro do FL Studio pela equipe do projeto, com sucesso
([detalhes](docs/TESTES.md)).

## Documentação

| Para usar | Sobre o som | Para desenvolver |
|---|---|---|
| [Instalação](docs/INSTALACAO.md) | [Motor de áudio](docs/MOTOR-DE-AUDIO.md) | [Arquitetura](docs/ARQUITETURA.md) |
| [Interface](docs/INTERFACE.md) | [Osciladores](docs/OSCILADORES.md) | [Compilação](docs/COMPILACAO.md) |
| [Presets](docs/PRESETS.md) | [Filtros](docs/FILTROS.md) | [Testes](docs/TESTES.md) |
| [Digiwaves](docs/DIGIWAVES.md) | [Envelopes](docs/ENVELOPES.md) e [LFOs](docs/LFOS.md) | [Parâmetros](docs/PARAMETROS.md) |
| [Limitações](docs/LIMITACOES.md) | [Router](docs/ROUTER.md) e [Vetor](docs/VETOR.md) | [Licenças](docs/LICENCAS.md) |
| [Novidades](docs/NOVIDADES.md) | [Efeitos](docs/EFEITOS.md) | [Análise das gravações](docs/ANALISE-DAS-GRAVACOES.md) |

## Licença

Código aberto sob a [GNU AGPL v3](LICENSE). As músicas feitas com o ES3 são de quem as fez.
*ES2* e *Logic Pro* são marcas da Apple Inc., citadas apenas como referência.
