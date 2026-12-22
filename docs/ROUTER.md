# Router (matriz de modulação)

São dez ligações iguais (D). Em cada uma, uma **fonte** move um **destino**; a fonte **via**, opcional, controla a quantidade.

```
quantidade = Int                                    sem via
quantidade = Int + (Int máx − Int) · via            com via
destino    += quantidade · fonte
```

O controle deslizante tem duas metades: a de baixo é a intensidade com o "via" no mínimo e a de cima, no máximo. Arraste pelo meio
para mover as duas. `b/p` desliga a ligação sem apagá-la e `inv` inverte o "via".

## Fontes

LFO 1, LFO 2, ENV 1, ENV 2, ENV 3, Pad-X, Pad-Y, Max (sempre +1), Kybd (±1 a cinco oitavas de C3), Velo, Bender, ModWhl, Touch,
Whl+To, Ctrl A–F, RndN01 (sorteio a cada nota), RndN02 (igual, mas desliza com o Glide e muda no legato) e SideCh (volume da
entrada auxiliar). Todas são do ES2 (D).

## Destinos

| Grupo | Destinos |
|---|---|
| Afinação | Pitch123, Pitch 1, Pitch 2, Pitch 3, Detune |
| Ondas | OscWaves, Osc1Wave–Osc3Wave, OscWaveB, Osc1WaveB–Osc3WaveB |
| Níveis | SineLev1, OscLScle, Osc1Levl–Osc3Levl, Amp, Pan |
| Filtros | Cutoff 1, Reso 1, Cutoff 2, Reso 2, LPF FM, Cut 1+2, Cut1inv2, FltBlend |
| Tempo | Lfo1Asym, Lfo1Curve, Lfo1Rate, ENV 2 e ENV 3 (ataque, queda, soltura, todos), Glide |

## Escala da afinação

Segue a tabela do manual (D), com interpolação linear em cents entre os pontos (I):

| Intensidade | 0,08 | 0,20 | 0,28 | 0,36 | 0,76 | 1,00 |
|---|---|---|---|---|---|---|
| Desvio | 10 c | 50 c | 1 semitom | 2 semitons | 1 oitava | 3 oitavas |

Destinos de tempo e velocidade são multiplicadores: +1,00 = ×10 e −1,00 = ×0,04 (D).
Limites de Detune e Amp são escolhas do ES3 (P).
