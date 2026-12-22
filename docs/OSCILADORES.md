# Osciladores

Legenda: **D** documentado · **G** gravações/imagem · **R** presets reais · **I** inferido · **P** provisório.

## Formas de onda

| Oscilador 1 | Oscilador 2 | Oscilador 3 |
|---|---|---|
| Digiwave | Digiwave | Digiwave |
| Triângulo | Ring (osc. 1 × quadrada do osc. 2) | Ruído |
| Dente de serra | Serra em sync | Serra em sync |
| Quadrada | Quadrada em sync | Quadrada em sync |
| Pulso | Triângulo | Triângulo |
| Senoide → FM | Dente de serra | Dente de serra |
| | Quadrada → pulso de 1% | Quadrada → pulso de 1% |

A ordem e o conteúdo são os do ES2 (D). Medido nas gravações (G):

- a dente de serra é **descendente**, com harmônicos em 1/k;
- a quadrada tem 50% de largura e o mesmo volume da serra;
- o pulso do oscilador 1 tem **33,35%** de largura; o ES3 usa 1/3;
- o triângulo cai com 1/k²;
- a senoide tem pico de 0,77 da serra;
- o ruído é branco entre 120 Hz e 15 kHz (±3 dB), com valor médio de 0,31.

## Funções especiais

- **FM (D/P):** a senoide do oscilador 1 é modulada pelo oscilador 2. O índice cresce com o quadrado do botão, até 8; o
  destino `Osc1WaveB` multiplica por até 8. A lei exata do ES2 não é pública.
- **Ring (D):** oscilador 1 multiplicado por uma quadrada na afinação do oscilador 2.
- **Sync (D):** o oscilador 1 reinicia o 2 e o 3. O reinício também é corrigido contra aliasing.
- **Ruído (D):** `Osc3Wave` negativo escurece e positivo afina o ruído, com 6 dB por oitava, de 18 Hz a 18 kHz.
- **Osc Start (D):** *free* começa em fase livre, *soft* no cruzamento por zero e *hard* no pico.

## Triângulo de mistura

As coordenadas são baricêntricas (D): em cada vértice soa um oscilador, em cada lado dois se cruzam e o terceiro fica mudo.
`OscLScle` multiplica a soma, de 0 (mudo) a +12 dB, antes do Drive (D). `Osc1Levl`–`Osc3Levl` somam ao nível de cada um.

## Digiwaves

O ES2 tem 100 ondas digitais que pertencem à Apple. O ES3 tem **100 ondas próprias**, geradas por fórmulas:

| Família | Quantidade | | Família | Quantidade |
|---|---|---|---|---|
| sine | 1 | | glas (vidro) | 8 |
| harm (harmônicos) | 8 | | fm | 8 |
| orgn (órgão) | 8 | | reed (palheta) | 6 |
| saw | 8 | | stng (corda) | 6 |
| sqr | 6 | | digi | 9 |
| puls | 6 | | clus (aglomerado) | 8 |
| sync | 8 | | vox (vogal) | 10 |

Elas ocupam o mesmo lugar e reagem aos mesmos destinos (`OscWaves` percorre a lista; `OscWaveB` troca a transição suave por
abrupta), mas **o timbre não é o do ES2**. O volume médio foi ajustado pelos presets reais que usam Digiwaves (R).

## Aliasing

O aliasing faz parte do som do ES2, sobretudo nas notas agudas. O ES3 usa por padrão a correção clássica de dois pontos
(*polyBLEP*), porque a queda de agudos dela coincide com a das gravações da serra e da quadrada:

| Frequência | Serra medida | Quadrada medida | Correção de 2 pontos (48 kHz) |
|---|---|---|---|
| 4,8 kHz | −0,29 dB | −0,36 dB | −0,28 dB |
| 7,8 kHz | −0,96 | −0,71 | −0,75 |
| 10,8 kHz | −1,37 | −1,40 | −1,45 |
| 13,8 kHz | −2,28 | −2,03 | −2,39 |
| 15 kHz | −2,75 | −2,83 | −2,86 |

As gravações também **descartam** um oscilador sem nenhuma correção. Isso é compatível com a hipótese, mas **não a prova**:
são capturas do YouTube, em que o codificador apaga boa parte dos sinais fracos.

O controle **Aliasing**, na página de ajustes avançados, vai de 0% (correção de 8 pontos, mais limpo) a 100% (sem correção).
O padrão, 50%, é a melhor aproximação obtida. Níveis medidos para a dente de serra a 44,1 kHz:

| Nota | 0% | 50% (padrão) | 100% |
|---|---|---|---|
| 60 (dó central) | −58 dB | −43 dB | −23 dB |
| 84 | −50 dB | −36 dB | −16 dB |
| 108 | −54 dB | −32 dB | −10 dB |
