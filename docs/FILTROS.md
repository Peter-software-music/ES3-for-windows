# Filtros

Legenda: **D** documentado · **G** gravações/imagem · **R** presets reais · **I** inferido · **P** provisório.

## Cortes e ressonâncias

Os botões de corte vão de 0 a 1 e cobrem dez oitavas, de 20 Hz a 20 kHz (I). No caráter **Clássico**, o padrão, o botão segue a comparação feita pela equipe
com o ES2 do Logic Platinum 5.5: **0.400 no ES2 equivale ao 0.608 da 1.5.3** (P). No caráter **ES3 1.5.3** vale a reta anterior,
`corte = 20 Hz · 2^(10·valor)`. Uma modulação de 1,00 desloca dez oitavas; com `Kybd` a 0,50 o corte acompanha o teclado de semitom em semitom, como no manual (D).

### Perto do fim do curso

No caráter Clássico, medido com o filtro 2 em 12 dB:

| Cut | 1.000 | 0.980 | 0.900 | 0.800 |
|---|---|---|---|---|
| Nível em 16 kHz | 0 dB | −0,7 dB | −7 dB | −17 dB |

### Ressonância com o Cut no máximo

Um filtro todo aberto não corta nada, e um pico em 20 kHz mal se ouve. Por isso, no caráter Clássico, com o botão *Cut* **no máximo**, a ressonância age como a banda *shelf*
de um equalizador: levanta **por igual** toda a faixa de 8,5 a 20 kHz, e quanto mais ressonância, mais forte. É um recurso do ES3, desenhado pela equipe com um
equalizador (P). Medido no som inicial, em 44,1 kHz, girando o *Res* de um dos filtros (os dois dão o mesmo resultado):

| Res | até 3 kHz | 4 a 5 kHz | 5 a 6 kHz | 6 a 7 kHz | 7 a 8,5 kHz | 8,5 a 10 kHz | 10 a 20 kHz |
|---|---|---|---|---|---|---|---|
| 0.25 | 0 dB | +0,1 dB | +0,6 dB | +2,0 dB | +4,1 dB | +5,6 dB | +6,0 dB |
| 0.50 | 0 dB | +0,6 dB | +2,5 dB | +6,0 dB | +9,5 dB | +11,4 dB | +12,0 dB |
| 0.74 | 0 dB | +1,9 dB | +6,1 dB | +11,1 dB | +15,1 dB | +17,2 dB | +17,8 dB |
| 1.00 | +0,1 dB | +5,3 dB | +11,4 dB | +17,1 dB | +21,2 dB | +23,4 dB | +24,0 dB |

- **Só vale com o botão no fim do curso.** Abaixo de 0.975, a ressonância é um pico no corte, como em qualquer filtro; dali até o máximo, um dá lugar ao outro. Um envelope que
  passa do máximo por um instante não cria o realce; um que fecha o filtro o desfaz, e o FM do filtro 2 também.
- Acima de 0.75 surgem, junto, frequências que não estão na onda: os **erros digitais**, espalhados por toda a faixa em vez de um apito em um ponto só.
- Com os dois filtros em série, os dois realces somados não passam de 24 dB.
- São 24 dB de verdade nos agudos. Se a saída passar do limite, abaixe o *Volume*.

## Banda da ressonância

Botão direito em *Res* > *Banda* escolhe outro formato. Cada filtro tem a sua, e o desenho dela aparece no meio do botão. Vale nos dois caracteres e em qualquer posição do *Cut*.

| Banda | O que faz |
|---|---|
| **Automática** | a ressonância do próprio filtro, um pico no corte. Com o *Cut* no máximo, o *shelf* descrito acima |
| **Pico largo** | uma montanha larga (Q 0,7) no corte, até 13 kHz |
| **Pico estreito** | uma montanha estreita (Q 6) no corte, até 13 kHz |
| **Shelf** | tudo acima de 8 kHz sobe por igual, esteja o *Cut* onde estiver |

As três últimas são um equalizador no lugar da ressonância, com até 24 dB: o filtro deixa de oscilar sozinho. Medido no filtro 1, com o *Cut* no máximo e *Res* em 0.70:

| | 2 kHz | 4 kHz | 6 kHz | 8,5 kHz | 10 kHz | 13 kHz | 16 kHz | 19 kHz |
|---|---|---|---|---|---|---|---|---|
| Pico largo | +0,7 | +2,6 | +5,1 | +9,0 | +11,7 | +16,7 | +11,3 | +4,3 |
| Pico estreito | 0 | 0 | +0,1 | +0,4 | +1,0 | +16,5 | +0,6 | −1,3 |
| Shelf e Automática | 0 | +0,7 | +7,6 | +15,5 | +16,5 | +16,7 | +16,4 | +15,3 |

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

**Caráter Clássico, o padrão.** Mais saturação e menos ganho que na 1.5.3 (P). Medido com uma dente de serra, e com uma senoide para os harmônicos em 100%:

| Drive | 25% | 50% | 75% | 100% | | Harmônico | 3º | 5º | 7º | 9º |
|---|---|---|---|---|---|---|---|---|---|---|
| Volume, Clássico | +2,9 dB | +4,4 dB | +5,1 dB | +5,7 dB | | Clássico | −12 dB | −18 dB | −24 dB | −29 dB |
| Volume, 1.5.3 | +2,7 dB | +5,0 dB | +6,9 dB | +8,4 dB | | 1.5.3 | −16 dB | −28 dB | −40 dB | −51 dB |

**Caráter ES3 1.5.3.** Um saturador suave com ganho (P). Em zero sobra só a curvatura `2·tanh(x/2)`, compatível com o terceiro harmônico de −38 dB visto na gravação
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
