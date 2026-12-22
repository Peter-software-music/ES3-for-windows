# Interface

A tela segue o desenho clássico do ES2, com base nas imagens de referência. **Tudo é desenhado por código** (`src/ui`): não há imagens
copiadas da Apple. Por isso a janela pode ir de 75% a 300%.

## Áreas

| Área | Conteúdo |
|---|---|
| Barra superior | Bypass, Compare, ◀ ▶, preset, Avançado, Side Chain |
| Esquerda | Tune, Analog, CBD, Glide, Bend range; osciladores 1, 2 e 3; triângulo de mistura |
| Centro | modos de teclado, Voices, Unison, Osc Start, Flt Reset; filtros, Drive, Blend, série/paralelo; o nome **es3** |
| Direita | Volume, Sine Level, Distortion, Tone, efeito de modulação, quadrado X/Y |
| Faixa do meio | RND e, abaixo dele, a página **Router** ou **Vector** |
| Parte de baixo | LFO 1, LFO 2, ENV 1, ENV 2, ENV 3 |
| Rodapé | controladores MIDI livres, Ctrl A–F |

## Gestos

| Quero | Faço |
|---|---|
| mudar um botão | arrasto para cima ou para baixo, ou uso a roda do mouse |
| ajuste fino | seguro **Shift** |
| voltar ao padrão | duplo clique |
| digitar um valor | botão direito > *Digitar valor…*; nos visores, duplo clique |
| copiar um valor de um controle para outro | botão direito > *Copiar valor* e *Colar valor* |
| automatizar | botão direito > *Automação (host)*: o menu do próprio programa de música |
| escolher uma Digiwave | clico no nome dela, no oscilador, ou arrasto o nome para percorrer a lista |
| acrescentar ou remover um ponto do vetor | **Shift** + clique ou **Alt** + clique |
| associar um controlador MIDI | mexo no controlador, clico no visor do Ctrl e escolho *Learn* |
| abrir ou importar | arrasto arquivos `.es3`, `.pst`, `.es3bank`, `.wav`, `.aif`, pastas ou ZIPs para a janela |
| saber o que um controle faz | paro o mouse sobre ele por dois segundos |
| ver a versão, os criadores e a licença | clico no nome **es3**, ao lado dos filtros. Ele fica verde quando o mouse passa por cima |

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
| *View* (tamanho da janela) | no menu de presets | botão |

*Compare* acende quando o som foi mudado e alterna entre ele e o original. A troca de barra não altera o painel do sintetizador.

## Skins

**Clássica** é a padrão. A **Escura** usa o azul que já existe nos osciladores, no vetor e no Router, e leva os tons claros para dentro do
vetor. Os itens selecionados e a intensidade dos botões ficam em verde.

## Avançado

| Grupo | Opções |
|---|---|
| Som | qualidade **Draft**, **Default** ou **HQ**; exportar sempre em HQ; Aliasing; transposição; vozes soando; uso do processador; silenciar tudo |
| Aparência | skin, barra superior, idioma (automático, português ou inglês), tamanho da janela, janela de ajuda, animações |
| Mouse | roda do mouse e velocidade dos botões |
| Presets e Digiwaves | importar e abrir as pastas |

Qualidade, Aliasing e transposição ficam no projeto. As demais opções valem para todas as janelas do ES3 neste computador.

O **idioma** muda os menus, as abas dos presets de fábrica, os ajustes, a ajuda e as mensagens. O que está escrito no painel do sintetizador
continua em inglês, como no original.

## RND

Sorteia o grupo escolhido, na intensidade do controle ao lado. Nunca muda Volume, filtro ligado, Tune, CBD, faixas do bend, modo de
teclado, Voices, Unison, osciladores ligados, Transpose, Aliasing, Ctrl A–F nem o ponto selecionado.

## Por que a imagem ficou mais nítida

Na versão 1.0.0, trilhos, linhas e letras pequenas caíam no meio dos pixels e saíam borrados. Agora cada linha, trilho e moldura é encaixada
nos pixels da tela, em qualquer tamanho de janela, e as letras pequenas são geradas pelo FreeType com ajuste à grade de pixels.

## Diferenças em relação às imagens de referência

- Nome e emblema próprios, no lugar dos da Apple.
- Acréscimos: página de ajustes avançados, janela de ajuda, skin escura e, no programa independente, um teclado na parte de baixo.
- A página do Router foi refeita a partir da descrição do manual, porque as imagens mostram a página Vector.
