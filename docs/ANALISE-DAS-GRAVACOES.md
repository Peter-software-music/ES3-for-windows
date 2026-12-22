# Análise das gravações de referência

As gravações foram usadas **só para medir**. Nenhum trecho delas está no programa nem no repositório, e o som do ES3 é todo calculado.

## O material

Sete arquivos FLAC de 48 kHz, estéreo, 24 bits, capturados do YouTube (cerca de 41 segundos no total):

| Arquivo | Duração | Arquivo | Duração |
|---|---|---|---|
| Saw | 4,9 s | Triangle | 6,4 s |
| Square | 8,9 s | Noise | 1,1 s |
| Pulse | 3,6 s | Melody | 7,5 s |
| Sine | 8,6 s | | |

## Limites do material

- O codificador do YouTube descarta sons fracos, altera os agudos e pode cortar acima de cerca de 16 kHz.
- Não se sabe a taxa de amostragem do projeto original, o preset exato nem se havia filtro ou efeito ligado.
- Os níveis entre arquivos podem ter sido normalizados.
- Formato FLAC não significa qualidade de estúdio: ele preserva o que já estava degradado.

Por isso, cada conclusão abaixo diz o quanto se pode confiar nela.

## O que foi medido

| Medida | Resultado | Confiança |
|---|---|---|
| Serra | harmônicos em 1/k, rampa **descendente** | alta |
| Quadrada | 50% de largura, mesmo volume da serra | alta |
| Pulso | largura de **33,35%** (1/3) | alta |
| Triângulo | harmônicos ímpares em 1/k², pico próximo ao da serra | alta |
| Senoide | pico de 0,77 da serra; 3º harmônico entre −63 e −72 dB | média: o volume pode ter sido alterado |
| Ruído | branco, ±3 dB de 120 Hz a 15 kHz; valor médio de 0,31 | média: só 1 segundo |
| Queda de agudos de serra e quadrada | parecida com a da correção de 2 pontos a 48 kHz, com até 0,4 dB de diferença; o codificador influi | baixa |
| Oscilador sem correção de aliasing | **descartado** entre 155 e 311 Hz | alta nessa faixa |
| Trecho com filtro | dois polos, corte de 1,05 a 1,12 kHz, Q de 0,64 a 0,65 | alta para a curva; o circuito não pode ser identificado |
| Saturação no trecho filtrado | 3º harmônico em −38 dB e 5º em −46 dB | média |
| Forma da queda dos envelopes (Melody) | inconclusiva; solturas curtas parecem exponenciais | baixa |

## A borda do ES2

Junto com as Digiwaves enviadas para a versão 1.5.0 vieram quatro ondas analógicas de **um único ciclo** (serra, senoide, quadrada e triângulo,
a 48 kHz), exportadas do ES2 por terceiros. Sem a compressão do YouTube, elas mostram com precisão como o ES2 desenha o salto da onda.

| Medida | Resultado | Confiança |
|---|---|---|
| Borda da serra e da quadrada | soma de impulsos de banda limitada: *sinc* de 8 pontos com janela de Hann | alta: erro eficaz de 0,0002 |
| Resposta | +1 dB entre 0,25 e 0,40 da taxa de amostragem; −2 dB em 0,5 | alta |
| Volume relativo das Digiwaves | não pode ser medido: os arquivos foram normalizados um a um | — |

Essa é a borda usada pelo ES3 com o Aliasing em 30%. O resultado vale para a versão do Logic em que as ondas foram exportadas, que não é
conhecida; o Logic Platinum 5.5 não foi medido. Os arquivos não estão no repositório.

## Da imagem de referência

| Observação | Uso no ES3 |
|---|---|
| LFO 1 em 0,500 Hz, com o controle a 42,6% | escala logarítmica de 0,01 a 100 Hz |
| "8 bars" e "1/2" nos controles sincronizados | posições 28 e 17 da lista de 35 valores |
| Trecho de 40,7% com Loop Smooth de 59,3% | o Smooth faz parte do ciclo do loop |
| Ícones das ondas a cada 30° | desenho e posições do botão de onda |

## Como foi feito

Transformada de Fourier com janelas longas sobre trechos estáveis, ajuste da afinação por harmônico, comparação com modelos (serra ideal com
correção de 2 e 4 pontos, filtros de estado variável e em escada) e escolha do modelo com menor erro. Um sinal de controle, sintetizado e
processado do mesmo jeito, serviu para saber quanto de cada diferença vinha do método.
