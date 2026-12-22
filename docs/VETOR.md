# Síntese vetorial

Legenda: **D** documentado · **G** gravações/imagem · **R** presets reais · **I** inferido · **P** provisório.

O envelope vetorial move duas coisas: a posição no **triângulo** de mistura e a posição no **quadrado** X/Y (o Pad), que por sua vez
move dois destinos à escolha. `Vector Mode` decide o que ele move: nada, a mistura, o X/Y ou os dois (D).

## Pontos

- De 3 a 16 pontos (D). Cada um guarda a posição no triângulo, a posição no quadrado e o tempo desde o ponto anterior.
- **Shift + clique** acrescenta um ponto; **Alt + clique** remove.
- Clique na tarja de cima: ponto de sustentação. Clique na tarja de baixo: início do loop.
- **Solo Point (D):** para o envelope e mantém o som no ponto selecionado, para ajustá-lo.

## Reprodução

- **Loop (D):** desligado, para a frente, para trás ou vai e volta; de 1 a 10 vezes ou sem fim.
- **Loop Rate (D):** no centro, usa os tempos dos pontos; para a esquerda, um valor de compasso ([LFOS.md](LFOS.md)); para a direita, em Hz.
- **Loop Smooth (D):** transição suave do fim para o começo do loop, em ms ou em % do ciclo. Na imagem, 40,7% do trecho mais 59,3% de
  Smooth somam 100%: o Smooth faz parte do ciclo (G).
- **Env Mode (D):** *Normal* vai para a etapa final ao soltar a tecla; *Finish* termina o que falta antes.
- **Curve (D):** `linear`, nove curvas convexas, nove côncavas, `hold+step` e `step+hold`. O expoente de cada curva é provisório (P).
- **Time Scaling (D):** de 10% a 1000%. **Fix Timing** grava a escala nos tempos e volta a 100%.
- Em *Alternate*, o Loop Rate vale para uma passada (P). A primeira passada já segue o Loop Rate (P).
