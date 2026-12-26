# Interface

A tela segue o desenho clássico do ES2, com base nas imagens de referência. **Tudo é desenhado por código** (`src/ui`): não há imagens
copiadas da Apple. Por isso a janela pode ir de 75% a 300%.

## Áreas

| Área | Conteúdo |
|---|---|
| Barra superior | Bypass, Compare, ◀ ▶, preset, Avançado, Side Chain; na moderna, também copiar, colar, desfazer, refazer e View |
| Esquerda | Tune, Analog, CBD, Glide, Bend range; osciladores 1, 2 e 3; triângulo de mistura |
| Centro | modos de teclado, Voices, Unison, Osc Start, Flt Reset; filtros, Drive, Blend, série/paralelo; o nome **es3** |
| Direita | Volume, Sine Level, Distortion, Tone, efeito de modulação, quadrado X/Y |
| Faixa do meio | RND e, abaixo dele, a página **Router** ou **Vector** |
| Parte de baixo | LFO 1, LFO 2, ENV 1, ENV 2, ENV 3 |
| Faixa de baixo | os macros e o volume, ou os controladores MIDI livres, Ctrl A–F |

## Gestos

| Quero | Faço |
|---|---|
| mudar um botão | arrasto para cima ou para baixo, ou uso a roda do mouse |
| ajuste fino | seguro **Shift** |
| voltar ao padrão | duplo clique |
| digitar um valor | botão direito > *Digitar valor…*; nos visores, duplo clique |
| desfazer e refazer | barra moderna, ou botão direito em qualquer controle |
| copiar um valor de um controle para outro | botão direito > *Copiar valor* e *Colar valor* |
| mudar o formato da ressonância | botão direito em *Res* > *Banda* ([formatos](FILTROS.md#banda-da-ressonância)) |
| automatizar | botão direito > *Automação (host)*: o menu do próprio programa de música |
| escolher uma Digiwave | clico no nome dela, no oscilador, ou arrasto o nome para percorrer a lista |
| acrescentar ou remover um ponto do vetor | **Shift** + clique ou **Alt** + clique |
| associar um controlador MIDI | na faixa *MIDI*, clico no visor do Ctrl, escolho *Learn* e mexo no controlador |
| abrir ou importar | arrasto arquivos `.es3`, `.pst`, `.es3bank`, `.wav`, `.aif`, pastas ou ZIPs para a janela |
| saber o que um controle faz | paro o mouse sobre ele por meio segundo; com uma dica aberta, a do controle seguinte aparece na hora |
| ver a versão, os criadores e a licença | clico no nome **es3**, ao lado dos filtros. Ele fica verde quando o mouse passa por cima |
| contar um problema | menu de presets > *Relatar um problema…* ([como funciona](#relatar-um-problema)) |

**Além do fim do curso.** Se o mouse passa do máximo ou do mínimo, o controle espera ele voltar ao ponto em que parou, em vez de reagir ao primeiro
movimento no sentido contrário. Vale para botões, faders, visores, triângulo e quadrado.

**O valor.** Enquanto você mexe, o valor aparece parado, logo abaixo do controle, com o mesmo desenho das dicas e dos avisos. No triângulo de mistura, os
cantos mostram a porcentagem de cada oscilador; no quadrado, os lados mostram X e Y, de -1.00 a 1.00.

## A faixa de baixo

| Botão | O que mostra |
|---|---|
| **Macro** | Detune, Wave, Cutoff, Reso, Mod, Atk, Dec, Sus e Rel, mais o volume. Cada macro muda vários parâmetros de uma vez; no centro, não muda nada ([alcance](MOTOR-DE-AUDIO.md#controladores)) |
| **MIDI** | os visores Ctrl A–F. O menu começa por *Learn*, tem os controladores mais usados à mão e a lista completa em quatro grupos |
| **Macro only** | deixa na janela só a barra superior e os macros |

## Animações

- **Série e paralelo:** o conjunto dos filtros gira um quarto de volta, em cerca de um segundo e meio. Em série, os dois ficam lado a lado; em
  paralelo, um acima do outro. Os botões continuam em pé e funcionando em qualquer posição.
- **Osciladores:** ao desligar um deles, clicando no número verde, duas folhas se fecham sobre os botões dele. Ao ligar, elas se abrem.

Quem preferir pode desligar as animações em *Avançado*: a troca passa a ser imediata.

## Barra superior

| | Clássica | Moderna |
|---|---|---|
| Aparência | metal, como o painel | escura, como a do Logic atual |
| Bypass, *Compare*, ◀ ▶, preset, Avançado, Side Chain | sim | sim |
| *Copy* e *Paste* (o som inteiro) | no menu de presets | botões |
| *Undo* e *Redo* | no botão direito de cada controle | botões |
| *View* (tamanho da janela) | no menu de presets | botão com setas: 1% por clique |

*Compare* acende quando o som foi mudado e alterna entre ele e o original. As setas de *Side Chain* ligam e desligam a entrada auxiliar. A troca de barra
não altera o painel do sintetizador.

## Os painéis RX1, RXM, RXP, RXE e RFM2

Um preset de um desses sintetizadores troca a tela por um painel só com os controles dele ([os presets](PRESETS.md#presets-rx1-rxm-rxp-rxe-e-rfm2)). É outra vista do mesmo ES3: cada
controle escreve nos parâmetros dele, com os mesmos gestos da tabela acima. Na barra aparecem *Voltar* e *Edição avançada*, que levam ao painel completo.

Também dá para escolher a tela em *Avançado*, depois que ela é liberada por um preset ([como](PRESETS.md#escolher-a-ui)). Nesse caso, só *Voltar* aparece.

## Skins

| Skin | ES3 | RX1, RXM, RXP, RXE e RFM2 |
|---|---|---|
| **Clássica**, a padrão | metal, como o ES2 | o desenho de cada original |
| **Escura** | o mesmo desenho, com o azul dos osciladores, do vetor e do Router nos fundos e o verde nos valores | os mesmos desenhos, em tons escuros |
| **Moderna** | grafite, botões pretos, valores em azul e luzes laranja | cinco telas próprias do ES3 |

Os controles do ES3 ficam no mesmo lugar nas três, e o som não muda. Menus, dicas, avisos e páginas acompanham a skin.

As telas clássicas dos cinco sintetizadores foram refeitas por código, a partir de imagens de referência, com os nomes do ES3 no lugar dos originais. Os controles que o
original não mostra na frente, como a afinação e o alcance do *bend*, ficam em uma faixa na parte de baixo.

## Avançado

| Grupo | Opções |
|---|---|
| Som | qualidade **Draft**, **Default** ou **HQ**; exportar sempre em HQ; Aliasing; **ondas dos osciladores** (do ES3 ou do ES2); **velocity** para o volume e o pan; camadas do oscilador 1; transposição; vozes soando; uso do processador; silenciar tudo |
| Valores padrão | *Salvar como padrão* guarda Aliasing, velocity, transposição e vozes. Eles passam a valer para os ES3 novos, o *Init* e o duplo clique; *Voltar aos de fábrica* desfaz |
| Aparência, avisos e mouse | skin; **UI** do ES3, RX1, RXM, RXP, RXE ou RFM2; mudar UI ao trocar preset; barra superior; idioma (automático, português ou inglês); tamanho da janela; janela de ajuda; animações; aviso de versão nova; roda do mouse e velocidade dos botões |
| Presets e Digiwaves | importar e abrir as pastas |

Qualidade, Aliasing, velocity, camadas e transposição ficam no projeto. As demais opções valem para todas as janelas do ES3 neste computador.

O **idioma** muda os menus, as abas dos presets de fábrica, os ajustes, a ajuda e as mensagens. O que está escrito no painel do sintetizador
continua em inglês, como no original.

**Velocity.** A velocity das notas já chega ao ES3, como no ES2: a ENV 3 tem o controle *Vel*, e o Router tem a fonte *Velo*. As duas opções de *Avançado* são um
atalho que vale para qualquer preset. O **pan de cada nota** do Piano roll do FL Studio não chega a plugins de terceiros; a velocity é o caminho para espalhar as notas.

## Boas-vindas

Aparecem na primeira abertura depois de cada instalação. Para quem já usava o ES3, trazem a **lista do que mudou** na versão nova; na primeira vez, três jeitos de começar. Um botão
troca de uma para a outra, e as duas deixam escolher o idioma, a skin e a barra. A lista fica guardada em *Ajuda* > *Novidades*.

## Sobre, Ajuda e avisos

As duas telas ficam no fim do menu de presets. *Ajuda* é o manual: 19 assuntos, com a explicação de cada parâmetro, receitas de sons, problemas comuns, as novidades e os
termos de uso. Menus, dicas, valores, avisos e páginas usam a mesma fonte e as mesmas cores.

Ao abrir, e a cada meia hora enquanto a janela está aberta, o ES3 consulta a página do projeto no GitHub e avisa quando há uma **versão nova**. O aviso não aparece sobre outra
tela nem enquanto você mexe em algo: ele espera. Com a janela atrás de outras, ou minimizada, o ícone do programa independente pisca na barra de tarefas. Pode ser adiado,
ignorado ou desligado em *Avançado*. Nenhum dado seu é enviado.

## Relatar um problema

No menu de presets, ou em *Avançado*, a página *Relatar um problema* tem um campo para o relato, um para o resumo e oito sobre o computador: aparelho, sistema, versão do sistema,
processador e memória, tela, programa de música, áudio e a versão do ES3.

- **Nada é lido sem você pedir.** Os campos começam vazios, menos o da versão do ES3. *Ler os dados deste computador* escreve neles o que o Windows informa, para você conferir,
  corrigir ou apagar antes de enviar. O ES3 não lê o seu nome, o nome do computador nem números de série.
- **Enviar** junta tudo em um texto só e abre a página do projeto no GitHub com ele já escrito. Falta um clique lá, no botão verde, com a sua conta, que é grátis. O texto também
  é copiado, caso a página abra vazia.
- O relato é **público**, como todos os do projeto. Não escreva nele o que não quer mostrar.
- *Copiar o texto* serve para mandar o relato por outro caminho.

## O programa independente

Tem a mesma tela, com um teclado embaixo e uma barra de título própria. O botão **Áudio e MIDI** abre os ajustes de som:

| Ajuste | Opções |
|---|---|
| Sistema | Windows Audio, Windows Audio de baixa latência, Windows Audio exclusivo, DirectSound e ASIO, conforme o computador |
| Taxa de amostragem | de 22.050 a 192.000 Hz, no modo comum e no DirectSound; nos outros, as que a placa aceita |
| Tamanho do buffer | dos menores que a placa aceita até 8.192 amostras. Os que só existem em outro sistema aparecem com o nome dele, e escolhê-los troca de sistema |
| Teclados MIDI | cada um liga e desliga com um clique; um teclado novo já entra ligado |

*Testar o som* toca uma nota curta pela saída escolhida. O contador de falhas mostra quando vale a pena aumentar o buffer.

## RND

Sorteia o grupo escolhido, na intensidade do controle ao lado. Nunca muda Volume, filtro ligado, Tune, CBD, faixas do bend, modo de
teclado, Voices, Unison, osciladores ligados, Transpose, Aliasing, macros, Ctrl A–F nem o ponto selecionado.

## Por que a imagem ficou mais nítida

Na versão 1.0.0, trilhos, linhas e letras pequenas caíam no meio dos pixels e saíam borrados. Agora cada linha, trilho e moldura é encaixada
nos pixels da tela, em qualquer tamanho de janela, e as letras pequenas são geradas pelo FreeType com ajuste à grade de pixels.

## Diferenças em relação às imagens de referência

- Nome e emblema próprios, no lugar dos da Apple.
- Acréscimos: página de ajustes avançados, manual, dicas, skins Escura e Moderna e, no programa independente, um teclado na parte de baixo.
- A página do Router foi refeita a partir da descrição do manual, porque as primeiras imagens mostravam a página Vector. Os cliques e a intensidade seguem um vídeo do ES2.
