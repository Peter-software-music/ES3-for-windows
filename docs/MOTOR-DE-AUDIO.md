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

**Velocity (D).** Como no ES2, a ENV 3 tem o controle `Vel` e o Router tem a fonte `Velo`. Em *Avançado*, *Velocity para o volume* e *para o pan* (extras do ES3) fazem
o mesmo em qualquer preset.

**Caráter do som.** Desde a 1.5.7 há um só, o clássico: a curva do Cut, a ressonância com o Cut no máximo, o Drive, a Distortion Hard e o brilho da serra que chegaram na
1.5.4. A opção de voltar ao motor da 1.5.3 saiu. Projetos e presets feitos com ela abrem com o corte dos filtros na mesma frequência e com o som clássico no resto. O
parâmetro `sound_character` continua na lista do host, sem efeito e sem automação, só para não mudar a ordem dos outros.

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

**Macros.** O motor soma os nove macros a uma cópia do som; os botões que eles alcançam não saem do lugar. No centro, não mudam nada. Os nomes são os
da imagem de referência (G), e o alcance foi escolhido para o ES3 (P):

| Macro | O que muda |
|---|---|
| Detune | osciladores 2 e 3 em sentidos opostos, até 50 cents |
| Wave | a forma de onda dos três, como o destino `OscWaves` |
| Cutoff, Reso | os dois cortes, até seis oitavas, e as duas ressonâncias |
| Mod | todas as intensidades do Router, de zero ao dobro |
| Atk, Dec, Rel | os tempos das ENV 2 e 3 |
| Sus | a sustentação das ENV 2 e 3 |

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

### Os agudos do HQ

Todo sintetizador perde um pouco de agudos perto de metade da taxa de amostragem. A 44,1 kHz, a correção de bordas tira cerca de 2 dB em 20 kHz nos três
modos: é o esperado, e não falta de aliasing. Na 1.5.0, porém, o HQ perdia muito mais quando os filtros estavam ligados. No dobro da taxa, um filtro
aberto em 20 kHz se comporta como um circuito e já começa a cortar em 10 kHz; na taxa normal, a conta digital quase não toca nos agudos. Isso era uma
falha, e foi corrigida: no fim do curso, o corte do HQ passa de 20 kHz.

| Perda com os filtros abertos, a 44,1 kHz | 15 kHz | 18 kHz | 20 kHz |
|---|---|---|---|
| Default | −1,2 dB | −2,2 dB | −9,3 dB |
| HQ, 1.5.0 | −6,5 dB | −12,5 dB | −18 dB |
| **HQ, 1.5.3** | **−1,9 dB** | **−3,7 dB** | **−6,2 dB** |

## Taxas e blocos

Testado de 22,05 a 192 kHz e em blocos de 1 a 4096 amostras. Os cortes de filtro param em 47% da taxa de amostragem.

## Desempenho medido

Uso de **um núcleo** do processador, a 44,1 kHz, com três osciladores e os dois filtros ligados. As duas versões foram medidas na mesma
máquina, um Windows do GitHub com AMD EPYC 7763:

| | 8 vozes | 32 vozes |
|---|---|---|
| 1.5.0, Draft / **Default** / HQ | 1,9% / **2,3%** / 3,8% | 7,5% / **8,6%** / 14,1% |
| 1.5.3, Draft / **Default** / HQ | 2,0% / **2,5%** / 4,2% | 7,9% / **9,4%** / 15,6% |

A 1.5.3 gasta cerca de 10% mais, por causa do Drive novo, do aliasing da senoide e dos agudos do HQ. Continua mais leve que a 1.0.0, que gastava uns
40% a mais que a 1.5.0. Com FM, FM do filtro, Distortion e Chorus ligados, o Default sobe para 3,3% e 12,1%, e o HQ para 5,7% e 20,8%. O número de vozes
pesa muito mais do que o modo: em um computador lento, diminuir *Voices* é o que mais ajuda.

O valor depende do computador. *Avançado* mostra o uso no seu, e os números de cada compilação estão no `RELATORIO-DE-TESTES.html` que
acompanha a versão.
