# Filtros

Legenda: **D** documentado · **G** gravações/imagem · **R** presets reais · **I** inferido · **P** provisório.

## Cortes e ressonâncias

Os botões de corte vão de 0 a 1 e cobrem dez oitavas: `corte = 20 Hz · 2^(10·valor)`, de 20 Hz a 20 kHz (I). Uma modulação de 1,00
desloca dez oitavas; com `Kybd` a 0,50 o corte acompanha o teclado de semitom em semitom, como no manual (D).

## Filtro 1

Filtro de estado variável de 12 dB por oitava, com os modos Lo, Hi, Peak, BR e BP (D). Na gravação do som inicial, o melhor
ajuste foi um filtro de dois polos com corte em torno de 1,1 kHz e **Q de 0,65** na ressonância mínima (G). Peak chega a
+12 dB e BP tem ganho 1 na ressonância mínima (P). Perto do máximo, oscila sozinho.

## Filtro 2

Passa-baixas em escada de quatro estágios, com saídas de 12, 18 e 24 dB (D; a topologia é P).

- **Ressonância (R):** a realimentação vai de 0,3 a 5,3 e o filtro oscila sozinho a partir de **0,74**. O limite vem de um preset
  real que tem os três osciladores desligados, ressonância 0,77 e só faz som por causa dessa oscilação.
- **Fat (D):** devolve os graves que a ressonância tira.
- **FM (D/P):** a senoide do oscilador 1 move o corte em até ±5 oitavas.
- **Flt Reset (D):** dá um impulso no início de cada nota, para a oscilação começar sempre igual.

## Drive

Um saturador suave com ganho (P). Em zero sobra só a curvatura `2·tanh(x/2)`, compatível com o terceiro harmônico de −38 dB visto na gravação
filtrada (G). Ao subir, o som entra mais forte no saturador, até +13 dB, e uma parte dele, até 30%, passa sem saturar. É essa parte que conserva o
desenho da onda: na 1.5.0, com até +32 dB e sem ela, quase tudo virava uma onda quadrada.

Medido com uma senoide no nível máximo de uma nota, com os dois overdrives da ligação em série:

| Drive | 0% | 25% | 50% | 75% | 100% |
|---|---|---|---|---|---|
| Volume | 0 dB | +2,8 dB | +5,3 dB | +7,3 dB | +8,9 dB |

De 0 a 100%, o pico da senoide passa de 1,39 para 1,22 vez o valor eficaz (1,41 é a senoide pura, 1,00 a quadrada) e o terceiro harmônico, de −34
para −16 dB. Na dente de serra, essa razão vai de 1,96 para 1,45.

## Série, paralelo e Blend

| Ligação | Blend −1 | Blend 0 | Blend +1 |
|---|---|---|---|
| Paralelo | só o filtro 1 | **os dois, com ganho 1 cada** | só o filtro 2 |
| Série | só o filtro 1 | 1 → 2 | só o filtro 2 |

- Paralelo (D): o Drive fica antes dos dois filtros. O ganho 1 no centro foi deduzido do volume de 30 presets reais: com meia
  mistura de cada, eles ficavam 5 dB abaixo dos outros (R).
- Série (D): há um overdrive entre os filtros. Valores positivos contornam parte do filtro 1; valores negativos acrescentam um
  overdrive antes do filtro 1 e contornam parte do filtro 2.

## Medidas

Com o corte em 1 kHz e ressonância zero, o ponto de −3 dB fica em 926 Hz no filtro 1 e em 983, 774 e 654 Hz no filtro 2
(12, 18 e 24 dB).
