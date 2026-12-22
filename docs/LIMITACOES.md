# Limitações conhecidas

O ES3 foi construído sem acesso a um ES2 real. **Ele não é uma cópia exata, e nada aqui deve ser lido como prova de fidelidade
perfeita.** Este documento separa o que se sabe do que foi escolhido.

## Graus de certeza

| Letra | Significado |
|---|---|
| **D** | Documentado pela Apple (manual e páginas de ajuda) |
| **G** | Observado nas gravações ou na imagem de referência |
| **R** | Conferido nos números gravados em 257 presets reais do ES2 |
| **I** | Inferido a partir do que está documentado |
| **P** | Provisório: escolha do ES3, porque não há informação pública |

## Onde o ES3 pode soar diferente

| Tema | Situação |
|---|---|
| Digiwaves | As 100 ondas são próprias. É a maior diferença conhecida (P) |
| Aliasing | A correção de 2 pontos é compatível com as gravações, mas não há prova de que seja a do ES2 (G) |
| Profundidade da FM | Índice até 8 com curva quadrática; `Osc1WaveB` multiplica por até 8 (P) |
| Filtro 1 | Q mínimo de 0,65 medido (G); o resto da curva de ressonância é P |
| Filtro 2 | O limiar de oscilação vem de um preset real (R); a topologia em escada é P |
| FM do filtro 2 | ±5 oitavas (P) |
| Envelopes | Curvas dos botões conferidas (R); forma exponencial com 20 dB no tempo ajustado, de medições de terceiros (I) |
| Analog | Máximo de ±50 cents e ±0,05 no corte (P) |
| Unison | As vozes se somam (R); espalhamento estéreo de 60% (P) |
| Efeitos | Faixas dos botões conferidas (R); circuitos internos são do ES3 (P) |
| Curvas do vetor | Os nomes são os do ES2; os expoentes são P |
| Sincronização | 1/2, 2 e 8 compassos conferidos; alguns valores longos são inferidos (I) |
| Velocidade do LFO 2 em Hz | Mesma faixa do LFO 1 (P) |

## O que o ES3 não faz

- Som surround, destino Diversity e modo MIDI mono (um canal por corda).
- Os controles *Macro* das versões recentes do Logic.
- Sincronizar a **posição** do LFO 2 com a música: só a velocidade acompanha o andamento.
- Abrir amostras ou tabelas de ondas. O ES2 também não fazia isso.

## Limitações do programa

- Só Windows de 64 bits. Não há versão para Mac, 32 bits ou processadores ARM.
- **Nunca foi executado dentro do FL Studio.** Veja [TESTES.md](TESTES.md).
- O instalador não tem assinatura digital: o Windows mostra um aviso, e o "Controle Inteligente de Aplicativos" pode bloqueá-lo.
- O side chain depende de como o programa hospedeiro liga a entrada auxiliar.
- A interface está em português, com os nomes dos controles em inglês, como no ES2.

## Comparações com outros sintetizadores

Synth1, Sylenth1, Access Virus TI e Roland JP-8080 aparecem na especificação só como contexto de época. Nenhum foi medido, e o ES3 não
afirma equivalência com eles.

## Fontes

- Manual *Logic Pro 9 Instruments* e *MainStage 2*, capítulo do ES2 (help.apple.com), e páginas atuais de ajuda do ES2 em
  support.apple.com/guide/logicpro. Foram consultados por meio de buscas, porque os sites não puderam ser abertos daqui.
- Imagem do painel e sete gravações enviadas com a especificação ([ANALISE-DAS-GRAVACOES.md](ANALISE-DAS-GRAVACOES.md)).
- Projetos citados em [PRESETS.md](PRESETS.md#créditos).
