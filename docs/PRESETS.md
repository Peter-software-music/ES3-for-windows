# Presets

## O menu

Clique no nome do preset, no alto da janela:

| Item | O que faz |
|---|---|
| *Próximo*, *Anterior* | percorrem a lista inteira, na ordem do menu, como as setas ◀ ▶ |
| *Copiar*, *Colar* | levam o som inteiro de um ES3 para outro |
| *Carregar…* | abre um `.es3` ou um `.pst` |
| *Salvar* | grava por cima do preset aberto; se o som ainda não tem um arquivo, pergunta onde salvar |
| *Salvar como* | `.es3`, `.pst` (Logic) ou **preset padrão**, o som com que cada ES3 novo começa |
| *Soundbanks* | criar, guardar o som atual, exportar e importar |
| *Importar* | uma pasta, arquivos ou ZIP, um soundbank, e *Restaurar os presets de fábrica* |
| *Mostrar a pasta do usuário* | abre `Documentos\ES3` |
| *Init* | volta ao som inicial |
| *Tamanho da janela* | de 75% a 300% |
| suas pastas | cada pasta importada ou criada vira **uma aba com o nome dela**; o que havia dentro fica dentro |
| **Factory presets 1** | 83 sons que mostram cada recurso, separados por assunto (Sync, FM, Ring, Envelopes…) |
| **Factory presets 2** | 42 sons para pop, eletropop, dance pop, eurodance e trance melódico: baixos, leads, acordes, plucks, pads, sequências e impactos |
| *Sobre*, *Ajuda* | a versão, os criadores e as licenças; o manual completo |

## A pasta no Windows

Os presets ficam em `Documentos\ES3\Presets`, e o menu é um espelho dela. Criar, renomear, mover ou apagar pastas e arquivos pelo
Explorador muda o menu em cerca de dois segundos. Podem ser deixados ali arquivos `.es3`, `.es3bank` e também `.pst`, que são convertidos ao
abrir.

### Os presets de fábrica

Eles são arquivos como os seus, nas pastas `Factory presets 1` e `Factory presets 2`. Quem já usava o ES3 antes da 1.5.6 continua com o nome antigo da primeira:
`Presets de fábrica do ES3`, ou `ES3 Factory Presets` em inglês. Você pode movê-los, renomeá-los, editá-los e apagá-los.

**O que uma atualização faz com a sua organização: nada.** O ES3 anota em `Documentos\ES3\Presets de fabrica.txt` o que já entregou, e por isso:

- nenhuma pasta ou arquivo que você apagou, moveu ou renomeou aparece de novo, nem depois de desinstalar e instalar;
- presets novos chegam sempre em **uma pasta nova**, abaixo das outras: `Factory presets 3`, `Factory presets 4` e assim por diante;
- um preset de fábrica que continua como veio, sem nenhuma alteração sua, pode ter o som corrigido.

*Importar* > *Restaurar os presets de fábrica* devolve os que foram apagados ou alterados.

### O preset padrão

*Salvar como* > *Preset padrão* guarda o som atual em `Documentos\ES3\Preset padrao.es3`. Ele vale para cada ES3 novo; projetos salvos não mudam. O mesmo
menu tem *Remover o preset padrão*.

## Soundbanks

Um soundbank é uma pasta de presets com um nome. *Criar soundbank…* cria a aba; *Guardar o som atual em* acrescenta sons a ela. *Exportar*
grava tudo em **um arquivo `.es3bank`**, que qualquer pessoa com o ES3 pode arrastar para a janela para receber a mesma aba. As Digiwaves
importadas não vão junto: só os nomes delas.

## Formato do ES3 (`.es3`)

É um arquivo de texto, uma linha por parâmetro. Só o que difere do padrão precisa aparecer:

```
ES3 preset
name = Baixo Redondo
category = Baixos
comment = Texto livre
osc1_wave = Sawtooth
env3_release = 250 ms
```

- Os IDs estão em [PARAMETROS.md](PARAMETROS.md). O valor pode ser um número cru ou o texto que o painel mostra (`30%`, `1/16`, `800 Hz`).
- Linhas com IDs desconhecidos são **guardadas** e gravadas de volta: um preset de uma versão futura não perde dados.
- Uma Digiwave importada aparece como `osc1_digiwave_bank` (a pasta) e `osc1_digiwave_name`.
- Um `.es3bank` é uma sequência de presets no mesmo arquivo.

Os **125 presets próprios** estão em `resources/presets`, nos arquivos `fabrica.es3bank` e `fabrica2.es3bank`. Nenhum foi copiado de outro sintetizador.

## Presets originais do ES2 (`.pst`)

O ES3 **abre e converte** presets do ES2 gravados pelo Logic ou pelo GarageBand:

- **um arquivo:** menu > *Carregar…*, ou arraste-o para a janela;
- **uma pasta ou um ZIP:** arraste para a janela, ou menu > *Importar* > *Pasta de presets…*. Tudo aparece em **uma aba com o nome da pasta**,
  com as subpastas dentro. Repetir a importação não duplica nem sobrescreve nada que você tenha alterado.

No Mac, os presets salvos pelo usuário costumam ficar em `~/Music/Audio Music Apps/Plug-In Settings/ES2`. O ES3 não traz presets da
Apple; use apenas arquivos que você tem o direito de usar.

### O que esperar

O som convertido é **o mais próximo que o ES3 consegue**, não uma cópia idêntica. Conferido com 257 arquivos `.pst` públicos, só para
análise (eles não acompanham o projeto): todos abriram e produziram som. Destes, 155 converteram sem nenhuma ressalva e 102 com
alguma. Em 91 desses 102 a única ressalva é o uso de Digiwaves, que deixa de existir quando as ondas do ES2 são importadas
([como](DIGIWAVES.md)). Nenhum foi comparado de ouvido com o ES2 original.

| Situação | O que o ES3 faz |
|---|---|
| Digiwaves | usa a onda original, se importada; senão, a nativa mais parecida |
| Fontes "via" pouco usadas | usa a numeração deduzida e avisa |
| Destino Diversity, posições surround, modo MIDI mono | não existem no ES3; avisa e ignora |
| Parâmetro ausente em arquivos antigos | usa o valor padrão do ES2 |

Os avisos aparecem na tela, acompanham o preset e ficam em `Documentos\ES3\Relatorios PST`, junto com **todos** os números do arquivo.

### Salvar em `.pst`

*Salvar como* > *.pst (Logic)…* grava o som atual no formato do ES2, na variante dos Macs com processador Intel ou Apple. O caminho de ida e volta foi
testado com os 257 arquivos públicos: exportar e abrir de novo **no ES3** devolve o mesmo som. **Falta conferir no Logic**, que não está
disponível para o projeto; guarde sempre uma cópia em `.es3`.

O que muda na exportação, porque o ES2 não tem equivalente: a transposição é somada à afinação dos osciladores, os macros são aplicados aos parâmetros
que eles alcançam, a ligação "via Max" vira uma intensidade fixa, Digiwaves nativas viram a do ES2 mais parecida, e o Aliasing, a qualidade, a Banda da
ressonância, as camadas do oscilador 1 e a descrição não são gravados. O ES3 avisa quando algo que se ouve precisou ser trocado ou ficou de fora.

## Presets RX1, RXM, RXP, RXE e RFM2

Os `.pst` de outros cinco sintetizadores clássicos do Logic abrem do mesmo jeito: um arquivo, uma pasta ou um ZIP. No ES3 eles têm nomes próprios: **RX1**, **RXM** (mono),
**RXP** (poly), **RXE** (*ensemble*) e **RFM2** (FM). O ES3 reconhece de qual deles é cada arquivo, monta um som equivalente com os próprios osciladores, filtros e envelopes
e avisa o que foi aproximado. As ondas são as do ES3, ou as do ES2 se você as importou; *Avançado* > *Ondas dos osciladores* escolhe.

**O painel.** Abrir um desses presets troca a tela por um painel só com os controles daquele sintetizador. Ele não é outro programa: é outra vista do mesmo ES3, e cada
controle escreve nos parâmetros dele. *Edição avançada* mostra o mesmo som no painel completo, e *Voltar* deixa o painel do ES3 até o próximo preset.

| Sintetizador | Semelhança estimada | O que fica diferente |
|---|---|---|
| **RX1** | 82% | o sub-oscilador e a onda principal são os do ES3; o caráter do filtro é o do ES2 |
| **RXM** | 85% | o overdrive e a queda do filtro seguem as curvas do ES3 |
| **RXP** | 84% | as cinco ondas somadas usam as camadas do oscilador 1; o chorus é o do ES3 |
| **RXE** | 82% | o conjunto (*ensemble*) usa o chorus do ES3 |
| **RFM2** | 82% | a FM usa a lei do ES3, que não é a mesma, e a onda do modulador é aproximada |

**O que a porcentagem quer dizer.** Cada controle recebeu um peso, pela importância no som, e uma nota, pelo quanto o ES3 reproduz o que a documentação pública
descreve. A porcentagem é a média. É uma **estimativa** (P): nenhum desses sintetizadores estava disponível para comparar o som. Se um preset soar errado, o arquivo
`.pst` e uma gravação dele ajudam a corrigir.

**Arquivos de versões antigas do Logic.** O tamanho do arquivo depende da versão que o gravou: as mais novas acrescentaram controles, sempre no fim. O ES3 aceita todos e dá
aos controles que faltam o valor padrão. Conferido com 261 presets reais de um Logic antigo, que não fazem parte do projeto:

| Sintetizador | Presets | Valores no arquivo | Valores nas versões mais novas |
|---|---|---|---|
| RX1 | 106 | 36 ou 37 | 40 |
| RXM | 14 | 13 ou 15 | 16 |
| RXP | 12 | 26 | 27 |
| RXE | 14 | 14 ou 16 | 17 |
| RFM2 | 115 | 60 ou 67 | 70 |

Todos abriram e produziram som. Nenhum foi comparado de ouvido com o original.

### Escolher a UI

Esses painéis também servem para criar os seus presets. Em *Avançado* > *Aparência, avisos e mouse*, a linha *UI* tem um botão para cada um.

- **Liberar:** cada UI é liberada quando você importa ou abre um preset daquele sintetizador, recente ou antigo. Um só já basta, e os que já estão na sua pasta valem. Até lá,
  o botão mostra um cadeado.
- **Trocar** de UI não muda o som. Se o som na tela não cabe nos controles dela, aparece um botão para começar pelo som inicial daquele sintetizador.
- **Init** mantém a UI e começa pelo som inicial dela.
- **Salvar:** o preset guarda a UI em que foi salvo, na linha `ui = rx1` do arquivo `.es3`, e o soundbank leva essa informação junto. Quem abrir o preset em outro
  computador vê a mesma UI, mas isso não libera os botões de *Avançado*.
- **Voltar** devolve o painel do ES3. Com uma UI escolhida por você, é o único botão que aparece; *Edição avançada* é para os presets que trazem a UI deles.
- ***Mudar UI ao trocar preset*:** ligado, cada preset abre com a UI dele. Desligado, a UI que está na tela continua.

## Dentro do arquivo `.pst`

### Como o arquivo é organizado

A Apple não publica este formato. O mapa abaixo reúne medições de projetos abertos (créditos no fim), presets de tutorial com
descrição pública e estatísticas dos 257 arquivos. Nenhum código de terceiros foi copiado.

| Trecho | Conteúdo |
|---|---|
| Cabeçalho, 24 bytes | tamanho, versão, quantidade de números, assinatura de 8 letras, código do instrumento (**214 = ES2**; os outros sintetizadores têm códigos próprios) |
| Assinatura `GAMETSPP` | números com o byte menos significativo primeiro |
| Assinatura `EMAGPPST` | o inverso (Macs antigos) |
| Variante mais antiga | um cabeçalho `GAMEPMAS` dentro do outro |
| Números | 154 a 189, conforme a versão do Logic; o parâmetro *n* está na posição *n* + 1 |
| Pontos do vetor | 15 grupos de 5 números: X, Y, Pad X, Pad Y, tempo em ms |
| Blocos extras | `NPAL` (vazio) e `VENV` (os pontos de novo, agora 16) |

### Mapa dos parâmetros

| *n* | Parâmetro | Unidade no arquivo |
|---|---|---|
| 0, 1 | Glide, Analog | ms, 0–1 |
| 2, 3 | Voices, modo (0 Poly, 1 Mono, 2 Legato) | |
| 4, 174 | Bend para cima, para baixo (−1 = igual) | semitons |
| 5, 6 | Tune, CBD | cents, 0–4 |
| 7, 8, 10, 11 | Osc. 1: semitom, cents, onda (0–104), Digiwave (0–99) | |
| 12–16, 17–21 | O mesmo para os osciladores 2 e 3 | |
| 22, 23 | Posição no triângulo | 0–1, 0–1,1547 |
| 24, 25 | Paralelo, Blend | |
| 26–29 | Filtro 1: modo, corte, ressonância; Drive | 0–1 |
| 30–34 | Filtro 2: inclinação, Fat, corte, ressonância, FM | 0–1 |
| 35, 36 | Sine Level, Volume | 0–1, dB |
| 37 + 5·*k* | Router *k* + 1: fonte, destino, via, intensidade, intensidade com via no máximo | |
| 87, 89, 90 | LFO 1: EG, velocidade, onda | ±ms, Hz |
| 91, 92 | LFO 2: velocidade (negativo = valor de compasso), onda | Hz |
| 93–97 | ENV 1: ataque com velocity mínima, queda, tipo, disparo, ataque com velocity máxima | ms |
| 98–104 | ENV 2: ataque mín., queda, tempo de sustentação, sustentação, soltura, ataque máx., Vel | ms |
| 105–111 | ENV 3, na mesma ordem | ms |
| 112–116 | Distortion, Tone, tipo de efeito, Speed, Intensity | dB, Hz, –, Hz, % |
| 117, 118 | Pad X, Pad Y | ±1 |
| 119–122 | Unison, osciladores 1, 2 e 3 ligados | |
| 127 | Distortion Hard | |
| 128–138 | Vetor: sustentação, loop (modo, vezes, ponto, velocidade), Env Mode, Solo, ponto selecionado, escala de tempo | |
| 140–144 | Vector Mode; destino e intensidade X e Y | |
| 145, 152, 153 | Filtro desligado, Flt Reset, Osc Start | |
| 151 | Último ponto do vetor | |
| 154 + 2·*k*, 155 + 2·*k* | Router *k* + 1: desligado, via invertido | |
| 175 | Curva do vetor | −1 a +1 (deduzido) |
| 176–181 | Ctrl A–F | número do CC |
| 182–188 | Surround e MIDI mono (sem equivalente) | |

Os números sem linha própria ficaram em zero em todos os arquivos, ou guardam só o estado da tela e do RND.

### Numeração do Router

**Fontes:** 0 LFO1 · 1 LFO2 · 2 ENV1 · 3 ENV2 · 4 ENV3 · 5 Max · 6 Kybd · 7 Velo · 8 Bender · 9 ModWhl · 10 Touch · 11 Ctrl A · 12 Ctrl B ·
13 Pad-X · 14 Pad-Y · 15–18 Ctrl C–F · 19 Whl+To\* · 20 RndN01 · 21 RndN02 · 22 SideCh\*

**Destinos:** 0 desligado · 1 Pitch123 · 2 Pitch 2 · 3 Pitch 3 · 4 Detune · 5 OscWaves · 6–8 Osc1–3Wave · 9 SineLev1 · 10 OscLScle ·
11–13 Osc1–3Levl · 14 Cutoff 1 · 15 Reso 1 · 16 Cutoff 2 · 17 Reso 2 · 18 LPF FM · 19 Cut 1+2 · 20 Cut1inv2 · 21 Amp · 22 Pan · 23 Lfo1Rate ·
24 Env2Dec · 25 Env2Time · 26 Env3Dec · 27 Env3Time · 28 Glide · 29 Pitch 1 · 30 FltBlend · 31–33 Osc1–3WaveB · 34 OscWaveB · 35 Env2Atck ·
36 Env3Atck · 37 Env2Rel · 38 Env3Rel · 39 Lfo1Asym\* · 40 Lfo1Curve\* · 41 Diversity\*

**Via:** 0 desligado · 1 Kybd · 2 Velo · 3 ModWhl · 4 Touch · 5 Ctrl A · 6 Ctrl B · 21 RndN02 · os demais\*

\* deduzido por eliminação ou analogia.

### Curvas conferidas

Estas grades foram testadas contra os valores gravados nos 257 arquivos, e o ES3 usa as mesmas:

| Controle | Curva | Acertos |
|---|---|---|
| Analog | posição², 127 passos | 79 de 79 |
| Sustain das ENV 2 e 3 | posição², 127 passos | 73 de 73 e 47 de 47 |
| Sine Level | posição², 100 passos | 49 de 50 |
| Glide | 5000 ms · posição³, 127 passos | 25 de 25 |
| Tempos de envelope | 10 000 ms · posição⁴, 127 passos | desvio médio de 0,18 passo |
| Distortion, Tone, Speed | 0–20 dB; 2–20 kHz e 0,1–10 Hz logarítmicos | grade regular |

### Conferência pelo volume

Quem programa presets procura volumes parecidos. Por isso, um erro sistemático no motor aparece como um grupo de presets alto ou
baixo demais. Comparando o volume dos 257 sons convertidos com as características de cada um, foi possível corrigir o ganho da
distorção, o nível das Digiwaves e a mistura dos filtros em paralelo, e confirmar a soma das vozes no unison. O que resta é uma
variação de **3,7 dB** entre presets, sem ligação clara com nenhum recurso. É um indício de coerência, não uma prova de fidelidade.

### Créditos

- [echoes-pro-studio](https://github.com/bramble-apps/echoes-pro-studio) (GPL-3.0): posições de vários parâmetros, medidas no Logic.
- [wavelength](https://github.com/austinginder/wavelength) (MIT): parte do mapa, a calibração dos tempos com sons do GarageBand e a ordem dos números do RX1 ao RFM2.
- [logicxkit](https://github.com/phierceweb/logicxkit) (Apache-2.0): lista de parâmetros do instrumento 214 e dos outros cinco sintetizadores.
