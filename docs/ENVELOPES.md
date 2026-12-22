# Envelopes

Legenda: **D** documentado · **G** gravações/imagem · **R** presets reais · **I** inferido · **P** provisório.

| | ENV 1 | ENV 2 | ENV 3 |
|---|---|---|---|
| Etapas | ataque e queda (D) | ataque, queda, sustentação, tempo de sustentação, soltura (D) | igual à ENV 2 |
| Destino fixo | — | — | volume da voz (D) |
| Disparo | Poly, Mono ou Retrig (D) | a cada nota | a cada nota |

## Tempos

- Todos os tempos vão de 0 a 10 000 ms, com a posição do botão elevada à **quarta potência** e 127 passos. Os números gravados em
  257 presets reais acompanham essa grade, com desvio médio de 0,18 passo (R).
- **Ataque:** subida linear (I). As duas metades do controle definem o tempo com velocity mínima e máxima (D).
- **Queda e soltura:** forma exponencial. O tempo ajustado é o que o nível leva para **cair 20 dB**; o trecho termina no dobro
  dele. O significado de "20 dB" vem de medições de terceiros sobre 12 sons do ES2 no GarageBand; o ES3 não as repetiu.
- **Sustain:** posição ao quadrado, como no ES2 (R).
- **Sustain Time (D):** no centro (∞) o nível fica parado; para baixo ele cai até zero, e para cima sobe até o máximo.
- **Vel (D):** com o valor no máximo, metade da velocity dá metade do nível.

## ENV 1

A letra acima do segundo controle alterna entre **D** (a queda começa logo depois do ataque) e **R** (espera a tecla ser solta).

## Modulação dos tempos

Os destinos `Env2Atck`, `Env2Dec`, `Env2Rel`, `Env2Time` e os da ENV 3 são escalados como no manual (D): +1,00 multiplica o tempo por 10
e −1,00 por 0,04.
