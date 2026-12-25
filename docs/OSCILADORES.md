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

**Brilho da serra.** No caráter Clássico, a dente de serra ganha um realce suave nos agudos: +0,7 dB em 4 kHz, +1,7 em 8 kHz, +2,4 em 12 kHz e +3 em 20 kHz (P). Vale
para a serra comum e a em sync. Ondas básicas e Digiwaves importadas tocam como estão no arquivo.

**Camadas do oscilador 1.** Em *Avançado*, o oscilador 1 pode tocar até cinco ondas juntas, cada uma com o seu volume: um triângulo, uma serra, uma quadrada e duas quadradas
graves, uma (*Sub -1*) e duas oitavas abaixo (*Sub -2*). Com qualquer uma acima de 0%, elas **tomam o lugar** da onda do botão; com todas em 0%, vale a do botão. Existem para os
presets RXP, que têm cinco ondas somadas, e servem para qualquer som.

## Funções especiais

- **FM (D/P):** a senoide do oscilador 1 é modulada pelo oscilador 2. O índice cresce com o quadrado do botão, até 8; o
  destino `Osc1WaveB` multiplica por até 8. A lei exata do ES2 não é pública.
- **Ring (D):** oscilador 1 multiplicado por uma quadrada na afinação do oscilador 2.
- **Sync (D):** o oscilador 1 reinicia o 2 e o 3. O reinício também é corrigido contra aliasing.
- **Ruído (D):** `Osc3Wave` negativo escurece e positivo afina o ruído, com 6 dB por oitava, de 18 Hz a 18 kHz.
- **Osc Start (D):** *free* começa em fase livre, *soft* no cruzamento por zero e *hard* no pico. O clique vem da subida do volume: em *soft* ela é
  gradual; em *free* a nota já nasce com parte do volume; em *hard*, com o volume inteiro e um reforço que dura poucos milésimos de segundo (P). Um
  ataque lento na ENV 3 apaga o clique nos três casos.

| Nível do clique (primeiros 2 ms, acima de 2 kHz) | soft | free | hard |
|---|---|---|---|
| senoide | −68 dB | −45 dB | −34 dB |
| dente de serra | −77 dB | −38 dB | −31 dB |

## Triângulo de mistura

As coordenadas são baricêntricas (D): em cada vértice soa um oscilador, em cada lado dois se cruzam e o terceiro fica mudo. O padrão é o centro, com
um terço de cada um.
`OscLScle` multiplica a soma, de 0 (mudo) a +12 dB, antes do Drive (D). `Osc1Levl`–`Osc3Levl` somam ao nível de cada um.

## Ondas básicas importadas

Senoide, triângulo, dente de serra, quadrada e pulso podem ser trocados por arquivos seus ([como](DIGIWAVES.md#as-ondas-básicas)). O oscilador continua
gerando a própria onda, com sync, largura de pulso e aliasing, e soma a **diferença** entre ela e a do arquivo, harmônico por harmônico (até 512). A do
pulso vale na largura em que foi gravada: 50% para `square` e um terço para `pulse`; longe dela, volta aos poucos à do ES3.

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
| **40% (padrão)** | um pouco mais áspero, a meio caminho entre 30% e 50%; escolhido de ouvido pela equipe | P |
| 50% | o padrão até a 1.5.4: correção de 2 pontos com 40% da força, pela semelhança com o Logic Platinum 5.5 | P |
| 65% | nenhuma correção | P |
| 100% | dobras ainda mais fortes do que sem correção | P |

O 50% equivale ao 80% da versão 1.0.0. Soma das dobras medida na dente de serra, a 44,1 kHz:

| Nota | 0% | 30% | **40%** | 50% | 100% |
|---|---|---|---|---|---|
| 60 (dó central) | −88 dB | −45 dB | −33 dB | −28 dB | −18 dB |
| 84 | −88 dB | −38 dB | −28 dB | −23 dB | −14 dB |
| 108 | −88 dB | −41 dB | −27 dB | −21 dB | −12 dB |

### A senoide

Uma senoide não tem bordas para corrigir, por isso até a 1.5.0 ela saía pura em qualquer posição. Agora o controle mistura nela a leitura em degraus
de uma tabela curta, como nos primeiros sintetizadores digitais (P): aparecem harmônicos agudos, que dobram como os das outras ondas. Vale também para a
FM, para o Ring e para a Digiwave *sine*. O *Sine Level* continua puro.

| Tudo o que não é a nota | 0% | 30% | **40%** | 50% | 100% |
|---|---|---|---|---|---|
| nota 36 | pura | −73 dB | −61 dB | −56 dB | −44 dB |
| nota 60 | pura | −61 dB | −49 dB | −44 dB | −32 dB |
| nota 72 ou mais | pura | −55 dB | −43 dB | −38 dB | −26 dB |

### Os graves do aliasing

Um oscilador sem correção também cria sons **abaixo** da nota, um ronco que muda a cada tecla. A 1.0.0 tinha esse ronco inteiro, e a 1.5.0 o retirou
por completo. Ele agora fica **9 dB abaixo** do que seria sem cuidado nenhum: faz parte da aspereza, sem disputar espaço com o baixo.

| Energia abaixo da nota | 1.0.0 em 80% | 1.5.0 em 50% | agora em 40% | agora em 50% | agora em 100% |
|---|---|---|---|---|---|
| nota 48 | −49 dB | −78 dB | −65 dB | −59 dB | −49 dB |
| nota 60 | −44 dB | −76 dB | −59 dB | −53 dB | −43 dB |
| nota 84 | −32 dB | −61 dB | −47 dB | −41 dB | −31 dB |
