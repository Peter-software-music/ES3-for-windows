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
| Digiwaves | As 100 ondas nativas são próprias (P). Com as do ES2 importadas, o timbre é o delas; o volume relativo entre elas não é conhecido (P) |
| Aliasing | 30% usa a borda medida em ondas do ES2 (G); o padrão de 40% foi escolhido de ouvido pela equipe (P). O da senoide é próprio (P) |
| Cut, Drive, Distortion Hard e Osc Start | Ajustados pela descrição de quem compara o ES3 com o Logic Platinum 5.5, sem gravações nem medição (P). Não se sabe se o ES2 atual se comporta igual |
| Ressonância com o Cut no máximo | Recurso do ES3: um realce plano de 8,5 a 20 kHz, desenhado pela equipe com um equalizador (P). A opção *Banda* também é só do ES3 |
| Brilho da serra | Escolha do ES3, a pedido da equipe (P) |
| Presets RX1, RXM, RXP, RXE e RFM2 | A porcentagem de semelhança é uma estimativa, sem comparação com o som original ([como](PRESETS.md#presets-rx1-rxm-rxp-rxe-e-rfm2)). As ondas são as do ES3 ou as do ES2 |
| Profundidade da FM | Índice até 8 com curva quadrática; `Osc1WaveB` multiplica por até 8 (P) |
| Filtro 1 | Q mínimo de 0,65 medido (G); o resto da curva de ressonância é P |
| Filtro 2 | O limiar de oscilação vem de um preset real (R); a topologia em escada é P |
| FM do filtro 2 | ±5 oitavas (P) |
| Envelopes | Curvas dos botões conferidas (R); forma exponencial com 20 dB no tempo ajustado, de medições de terceiros (I) |
| Analog | Máximo de ±50 cents e ±0,05 no corte (P) |
| Unison | As vozes se somam (R); espalhamento estéreo de 60% (P) |
| Efeitos | Faixas dos botões conferidas (R); circuitos internos são do ES3 (P) |
| Macros | Os nomes são os do ES2 atual (G); o que cada um alcança foi escolhido para o ES3 (P) |
| Curvas do vetor | Os nomes são os do ES2; os expoentes são P |
| Sincronização | 1/2, 2 e 8 compassos conferidos; alguns valores longos são inferidos (I) |
| Velocidade do LFO 2 em Hz | Mesma faixa do LFO 1 (P) |

## O que o ES3 não faz

- Som surround, destino Diversity e modo MIDI mono (um canal por corda).
- Sincronizar a **posição** do LFO 2 com a música: só a velocidade acompanha o andamento.
- Abrir amostras longas. Só ondas de **um ciclo** podem ser importadas, como Digiwaves.

## Limitações do programa

- Só Windows de 64 bits. Não há versão para Mac, 32 bits ou processadores ARM.
- A versão 1.0.0 foi testada no FL Studio pela equipe do projeto; as seguintes passam por testes automáticos fora dele. Veja [TESTES.md](TESTES.md).
- Os arquivos `.pst` gravados pelo ES3 ainda não foram abertos no Logic.
- O instalador não tem assinatura digital: o Windows mostra um aviso, e o "Controle Inteligente de Aplicativos" pode bloqueá-lo.
- O pan por nota do Piano roll do FL Studio não chega a plugins de terceiros. O ES3 tem *Velocity para o pan* em *Avançado*.
- O side chain depende de como o programa hospedeiro liga a entrada auxiliar.
- O relato de problemas precisa de uma conta no GitHub: o ES3 não guarda nenhuma senha ou chave para publicar em seu nome.
- Os menus, avisos, dicas e o manual existem em português e inglês; os nomes no painel ficam em inglês, como no ES2.
- Presets e projetos guardam o nome das Digiwaves importadas, não as ondas. Em outro computador, elas precisam ser importadas também.

## Comparações com outros sintetizadores

Synth1, Sylenth1, Access Virus, Nord Lead e Roland JP-8080 aparecem na especificação só como contexto de época e inspiração. Nenhum foi medido, e o ES3 não
afirma equivalência com eles.

## Fontes

- Manual *Logic Pro 9 Instruments* e *MainStage 2*, capítulo do ES2 (help.apple.com), e páginas atuais de ajuda do ES2 em
  support.apple.com/guide/logicpro. Foram consultados por meio de buscas, porque os sites não puderam ser abertos daqui.
- Imagem do painel e sete gravações enviadas com a especificação ([ANALISE-DAS-GRAVACOES.md](ANALISE-DAS-GRAVACOES.md)).
- Páginas dos cinco sintetizadores que o ES3 chama de RX1, RXM, RXP, RXE e RFM2, nos mesmos sites, também consultadas por meio de buscas.
- Projetos citados em [PRESETS.md](PRESETS.md#créditos).
