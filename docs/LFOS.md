# LFOs

Legenda: **D** documentado · **G** gravações/imagem · **R** presets reais · **I** inferido · **P** provisório.

| | LFO 1 | LFO 2 |
|---|---|---|
| Cópias | um por voz, reinicia a cada nota (D) | um só para todas as vozes (D) |
| Velocidade | 0 (DC) a 100 Hz (D) | 0 (DC) a 100 Hz (P) ou sincronizada ao andamento (D) |
| Extra | EG: entrada ou saída gradual (D) | — |

- **Velocidade:** escala logarítmica de 0,01 a 100 Hz. Na imagem de referência, 0,500 Hz aparece a 42,6% do curso; a fórmula dá
  42,5% (G). Em DC, a saída é um valor constante, útil para somar uma quantidade fixa.
- **EG:** ±10 000 ms. Para cima, o LFO entra aos poucos; para baixo, some aos poucos.
- **Ondas (D):** triângulo, serra, serra invertida, quadrada de 0 a +1, quadrada de −1 a +1, sorteio em degraus e sorteio suave.
- **Lfo1Asym e Lfo1Curve (D/P):** deslocam o centro e curvam a onda do LFO 1.

## Sincronização

O controle abaixo do centro escolhe um de **35 valores**, do mais rápido, junto ao centro, ao mais lento, na ponta:

```
1/64T 1/64 1/64.  1/32T 1/32 1/32.  1/16T 1/16 1/16.  1/8T 1/8 1/8.  1/4T 1/4 1/4.  1/2T 1/2 1/2.
1 bar T  1 bar  1 bar .   2 bars T  2 bars   3  4  5  6  8  10  12  16  20  24  28  32 bars
```

O manual cita de 1/64 a 32 compassos, com tercinas e pontuadas (D). As posições de 1/2 e 8 compassos saem da imagem (G) e a de 2
compassos, de um preset de tutorial documentado (R). Os valores 3, 5, 6, 10, 12, 16, 20, 24 e 28 compassos são inferidos (I).
O mesmo conjunto vale para o Loop Rate do envelope vetorial. O ES3 acompanha o andamento, não a posição da música (P).
