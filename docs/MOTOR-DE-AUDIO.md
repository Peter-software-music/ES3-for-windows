# Motor de áudio

Legenda usada em todos os documentos (detalhes em [LIMITACOES.md](LIMITACOES.md)):
**D** documentado pela Apple · **G** observado nas gravações ou na imagem de referência · **R** conferido nos números de
presets reais do ES2 · **I** inferido · **P** provisório, escolha do ES3.

## Vozes

| Item | Valor | Base |
|---|---|---|
| Polifonia (`Voices`) | 1 a 32 | D |
| Reserva para vozes que estão sumindo | 16, desvanecem em 3 ms | P |
| Quem cede o lugar | soltas e mais fracas primeiro; depois, a mais antiga | P |
| Volume de cada voz | 0,30 | P |

**Modos de teclado (D).** *Poly* toca acordes. *Mono* toca uma nota e dispara os envelopes a cada tecla. *Legato* toca uma
nota e só dispara os envelopes quando não há tecla presa; o Glide também só atua em notas ligadas.
Ao soltar uma tecla em Mono, o som volta para a tecla ainda presa sem novo disparo (P).

**Unison (D).** Em Mono e Legato, empilha tantas vozes quanto `Voices`. Em Poly, usa duas vozes por nota.
A desafinação vem do botão Analog; as vozes se espalham no estéreo até 60% (P). As vozes **se somam**, sem compensação
de volume: é o que melhor iguala o volume dos 52 presets reais em unison monofônico ao dos demais (R).

## Afinação

- Faixa das notas: qualquer nota MIDI, mais `Tune`, `Transpose` (extra do ES3), Bend e modulações.
- Maior erro medido entre as notas 12 e 108: **0,0008 cent**.
- **Analog (D/P):** sorteia afinação e corte a cada nota. No máximo, ±50 cents (P) e ±0,05 no corte (P). A posição do botão
  é elevada ao quadrado, como no ES2 (R).
- **CBD (D):** compensa batimentos ao longo do teclado, com referência em C3.
- **Glide (D):** tempo constante de 0 a 5000 ms, com a curva de botão do ES2 (R), linear em semitons (I).

## Controladores

Pitch bend com faixas separadas para cima e para baixo, roda de modulação, aftertouch, pedal de sustentação (CC 64),
CC 120, 121 e 123 em diante, e seis controladores livres (Ctrl A–F). Suavização: 5 ms para parâmetros, 8 ms para CCs e
3 ms para o bend (P), para não haver "degraus" audíveis.

## Qualidade

Em *Avançado* há três modos (P; o ES2 não tem essa opção). Os osciladores são os mesmos nos três: afinação, volume e timbre não mudam, e o
Aliasing continua sendo um ajuste à parte.

| Modo | O que muda | Quando usar |
|---|---|---|
| **Draft** | modulação recalculada a cada 32 amostras | muitos ES3 no mesmo projeto, computador mais simples |
| **Default** | a cada 16 amostras | uso normal |
| **HQ** | a cada 8 amostras; FM, filtros, saturação e Distortion no **dobro da taxa**, com bem menos dobras criadas por eles | som mais limpo e moderno, exportação final |

*Exportar sempre em HQ* usa o HQ só quando o programa de música grava o arquivo, seja qual for o modo escolhido para tocar. A troca de modo faz um
silêncio de cerca de um milésimo de segundo e nunca estala.

## Taxas e blocos

Testado de 22,05 a 192 kHz e em blocos de 1 a 4096 amostras. Os cortes de filtro param em 47% da taxa de amostragem.

## Desempenho medido

Uso de **um núcleo** do processador, a 44,1 kHz, com três osciladores e os dois filtros ligados. As duas versões foram medidas na mesma
máquina, um Windows do GitHub com AMD EPYC 9V45:

| | 8 vozes | 32 vozes |
|---|---|---|
| 1.0.0 | 1,9% | 7,5% |
| 1.5.0, Draft | 1,2% | 4,8% |
| **1.5.0, Default** | **1,4%** | **5,3%** |
| 1.5.0, HQ | 2,4% | 8,6% |

Com FM, FM do filtro, Distortion e Chorus ligados, o Default sobe para 1,8% e 6,8% (na 1.0.0, 2,2% e 8,2%), e o HQ para 3,1% e 11,5%. O
número de vozes pesa muito mais do que o modo: em um computador lento, diminuir *Voices* é o que mais ajuda.

O valor depende do computador. *Avançado* mostra o uso no seu, e os números de cada compilação estão no `RELATORIO-DE-TESTES.html` que
acompanha a versão.
