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

O ES2 tem 100 ondas digitais que pertencem à Apple. O ES3 tem **100 ondas próprias**, geradas por fórmulas, e aceita as que você importar,
inclusive as do ES2: veja [DIGIWAVES.md](DIGIWAVES.md).

| Família | Quantidade | | Família | Quantidade |
|---|---|---|---|---|
| sine | 1 | | glas (vidro) | 8 |
| harm (harmônicos) | 8 | | fm | 8 |
| orgn (órgão) | 8 | | reed (palheta) | 6 |
| saw | 8 | | stng (corda) | 6 |
| sqr | 6 | | digi | 9 |
| puls | 6 | | clus (aglomerado) | 8 |
| sync | 8 | | vox (vogal) | 10 |

As ondas reagem aos mesmos destinos: `OscWaves` percorre a lista, `OscWaveB` troca a transição suave por abrupta. Nas importadas, elas
percorrem as ondas da mesma pasta. Com as nativas, **o timbre não é o do ES2**. O volume médio foi ajustado pelos presets reais que usam
Digiwaves (R).

## Aliasing

O aliasing faz parte do som do ES2, sobretudo nas notas agudas. O controle, na tela *Avançado*, escolhe como as bordas da onda são
corrigidas, sem degraus entre uma posição e outra:

| Posição | Como soa | Base |
|---|---|---|
| 0% | o mais limpo possível: correção de 32 pontos, dobras abaixo de −100 dB até 17,6 kHz | P |
| 30% | a borda do próprio ES2, medida em ondas que ele gerou ([como](ANALISE-DAS-GRAVACOES.md#a-borda-do-es2)) | G |
| **50% (padrão)** | mais áspero: correção de 2 pontos com 40% da força; escolhido de ouvido, pela semelhança com o Logic Platinum 5.5 | P |
| 65% | nenhuma correção | P |
| 100% | dobras ainda mais fortes do que sem correção | P |

O 50% equivale ao 80% da versão 1.0.0. Soma das dobras medida na dente de serra, a 44,1 kHz:

| Nota | 0% | 30% | 50% | 100% |
|---|---|---|---|---|
| 60 (dó central) | −88 dB | −45 dB | −28 dB | −18 dB |
| 84 | −88 dB | −38 dB | −24 dB | −15 dB |
| 108 | −88 dB | −41 dB | −27 dB | −19 dB |

### Os graves que o aliasing somava

Um oscilador sem correção também cria sons **abaixo** da nota, um ronco que muda a cada tecla. Isso acontecia na versão 1.0.0. Com a borda
medida do ES2, eles ficariam em torno de −67 dB, abaixo do que se ouve; portanto **não são do ES2**, e foram retirados. O erro da correção
passa por um filtro na altura da nota: ficam os agudos ásperos, sem o ronco.

| Energia abaixo da nota | 1.0.0 em 80% | 1.5.0 em 50% | 1.5.0 em 100% |
|---|---|---|---|
| nota 48 | −49 dB | −78 dB | −68 dB |
| nota 60 | −44 dB | −76 dB | −66 dB |
| nota 84 | −32 dB | −61 dB | −51 dB |
