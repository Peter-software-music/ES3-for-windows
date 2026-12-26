# Novidades

## 1.5.7

**Três skins**

- **Clássica:** o ES3 de sempre, e cinco telas novas. RX1, RXM, RXP, RXE e RFM2 agora têm o desenho dos sintetizadores originais, refeito por código a partir de imagens
  de referência.
- **Escura:** as mesmas telas, para pouca luz.
- **Moderna:** um painel novo para o ES3, em grafite, com botões pretos e valores em azul. Cada controle continua no mesmo lugar. As cinco telas da versão anterior
  passaram para esta skin.
- A escolha fica em *Avançado* e nas boas-vindas, e vale para todos os projetos ([detalhes](INTERFACE.md#skins)).

**Escolher a UI**

- **As UIs do RX1, RXM, RXP, RXE e RFM2 voltaram a *Avançado***, para você criar presets nelas. Cada uma é liberada quando você importa um preset daquele sintetizador,
  recente ou antigo. Até lá, ela aparece com um cadeado.
- **O preset guarda a UI** em que foi salvo, e o soundbank leva essa informação junto. O *Init* mantém a UI que está na tela e começa pelo som inicial dela.
- Com uma UI escolhida por você, só aparece o botão *Voltar*. *Edição avançada* surge quando é o preset que traz a UI ([detalhes](PRESETS.md#escolher-a-ui)).

**Router e Vector**

- **Cliques como no ES2:** o campo acende enquanto está pressionado, ou enquanto o menu dele está aberto.
- **Intensidade** com o desenho do ES2: um "+", um "-" e uma bolinha no zero, que zera a ligação. Com um *via*, o triângulo se divide em dois, um para cada limite.

**Avançado**

- A página foi reorganizada para receber as UIs. Tudo o que havia nela continua lá, menos o *Caráter do som*.
- **O som clássico é o único.** Presets e projetos feitos com a opção *ES3 1.5.3* mantêm a frequência do corte e passam a ter o Drive e o brilho clássicos. Uma automação
  do Cut gravada no programa de música até a 1.5.3 vai soar mais aberta.

## 1.5.6

**Presets RX1, RXM, RXP, RXE e RFM2**

- São os nomes, no ES3, dos cinco sintetizadores do Logic que ele lê além do ES2. Os painéis são os mesmos da versão anterior.
- **Os presets deles agora abrem.** A 1.5.4 recusava os arquivos gravados por versões antigas do Logic, com o aviso de que faltavam valores ("37 de 40"). Eles estavam
  inteiros: versões mais novas do Logic acrescentaram controles no fim do arquivo, e o ES3 exigia todos. Agora os que não existiam valem o padrão
  ([detalhes](PRESETS.md#presets-rx1-rxm-rxp-rxe-e-rfm2)).
- **Basta abrir um preset** para a tela mudar. Eles tocam com as ondas do ES3, ou com as do ES2 se você as importou. A importação de ondas desses cinco saiu do programa.

**Som**

- **Ressonância com o Cut no máximo:** levanta por igual toda a faixa de 8,5 a 20 kHz, até 24 dB, como a banda *shelf* de um equalizador. Acima de 75%, aparecem os erros
  digitais. Fora do máximo, ela é um pico no corte, como sempre ([medidas](FILTROS.md#ressonância-com-o-cut-no-máximo)).
- **Banda:** com o botão direito em *Res*, a ressonância pode ser um pico largo, um pico estreito ou um *shelf* acima de 8 kHz em qualquer posição do Cut.
- **Aliasing:** o padrão agora é **40%**. Os sons e projetos salvos continuam com o valor que tinham.
- Projetos e presets da 1.5.4 com o Cut no máximo e a ressonância acima de zero mudam de som, por causa da correção. Os de versões anteriores continuam iguais.

**Presets e pastas**

- **Uma atualização não mexe na sua organização.** Pastas de fábrica apagadas, movidas ou renomeadas não voltam mais, nem depois de desinstalar e instalar de novo.
- Presets novos virão sempre em uma pasta à parte, abaixo das outras: *Factory presets 3*, *4* e assim por diante. Em uma instalação nova, a primeira se chama
  *Factory presets 1*; quem já tinha o ES3 continua com o nome antigo.

**Avisos e ajuda**

- **Lista de mudanças** na tela de boas-vindas, a cada versão instalada. Ela fica guardada em *Ajuda* > *Novidades*.
- **Aviso de versão nova com o ES3 aberto.** Ele agora confere a cada meia hora; antes, só ao abrir a janela, uma vez por dia. Vale a partir desta versão: as anteriores
  não recebem a correção sozinhas.
- **Relatar um problema:** uma página para contar o que aconteceu, com campos sobre o computador, que o ES3 preenche se você pedir. O texto vai pronto para o GitHub
  ([como funciona](INTERFACE.md#relatar-um-problema)).

## 1.5.4

**Som, mais perto do ES2**

- **Cut** com a curva do ES2: 0.400 corta o que antes só cortava em 0.608, e perto do fim do curso o filtro solta mais agudos ([medidas](FILTROS.md#cortes-e-ressonâncias)).
- **Ressonância com o corte no máximo** agora se ouve: levanta parte dos agudos e, acima de 80%, traz frequências ásperas, parecidas com FM (refeita na 1.5.6).
- **Drive:** menos ganho e mais saturação, com harmônicos mais fortes. **Distortion Hard** ficou bem mais agressiva.
- **Dente de serra** mais brilhante, cerca de +2 a +3 dB entre 10 e 20 kHz. Ondas importadas não são alteradas.
- **Velocity para o volume e para o pan**, no botão *Avançado*. Funciona com a velocity do Piano roll.
- Quem preferir o som anterior tem a opção **Caráter do som: ES3 1.5.3** em *Avançado*. Projetos e presets salvos já abrem com ela e continuam iguais. (A opção saiu na 1.5.7.)

**Presets de mais cinco sintetizadores**

O ES3 agora abre os `.pst` de mais cinco sintetizadores do Logic, um a um, em pastas ou em ZIP. A porcentagem é uma **estimativa**, feita controle por controle
com a documentação pública; nada foi comparado com o som original ([detalhes](PRESETS.md#presets-rx1-rxm-rxp-rxe-e-rfm2)).

| RX1 | RXM | RXP | RXE | RFM2 |
|---|---|---|---|---|
| 82% | 85% | 84% | 82% | 82% |

**Presets e ondas**

- **Factory presets 2:** 42 sons novos para pop, eletropop, dance pop, eurodance e trance melódico, em uma pasta à parte.
- As **100 Digiwaves nativas são arquivos** em `Documentos\ES3\Digiwaves`: podem ser abertas, trocadas, movidas, renomeadas e apagadas, e o ES3 acompanha.

**Tela**

- **Boas-vindas** na primeira abertura depois de instalar, com idioma, skin e barra à mão.
- Página **Avançado** redesenhada, com **valores padrão seus** para Aliasing, caráter, velocity, transposição e vozes.
- **Volume** começa em 0 dB.
- Números no formato do ES2: Analog e Sine Level em 0.000, filtros em 0.00, Cut em 0.000 e Glide em 0.0.
- No Router, a linha selecionada fica mais clara.

**Correção**

- Uma mudança feita na pasta logo ao abrir o ES3 podia passar despercebida pelo menu.

## 1.5.3

**Som**

- **Drive** refeito como saturador com ganho: engrossa e aumenta o volume, sem transformar a onda em uma quadrada ([medidas](FILTROS.md#drive)).
- **Osc Start:** *free* tem um clique moderado, *hard* um clique forte, e *soft* continua sem clique.
- **Aliasing:** os graves que ele cria voltaram, bem discretos, e a **senoide** também passou a reagir ao controle, nas três qualidades.
- **HQ mais aberto:** com os filtros abertos, os agudos perto de 20 kHz não somem mais ([o que acontecia](MOTOR-DE-AUDIO.md#os-agudos-do-hq)).
- **Ondas básicas suas:** arquivos chamados `sine`, `triangle`, `saw`, `square` ou `pulse` tomam o lugar das ondas básicas do ES3, sem aparecer na lista
  de Digiwaves. A opção fica em *Avançado* ([como](DIGIWAVES.md#as-ondas-básicas)).
- O triângulo de mistura começa no **centro**, com os três osciladores no mesmo volume. Projetos e presets salvos continuam como estavam.
- **Nove macros:** Detune, Wave, Cutoff, Reso, Mod, Atk, Dec, Sus e Rel mudam vários parâmetros de uma vez.
- Com tudo isso, o motor usa cerca de 10% mais processador que o da 1.5.0 ([medidas](MOTOR-DE-AUDIO.md#desempenho-medido)).

**Tela**

- Faixa de baixo com os botões **Macro**, **MIDI** e **Macro only**, que deixa na janela só os macros e a barra superior.
- **Porcentagem de cada oscilador** nos cantos do triângulo, e os valores de X e Y no quadrado, enquanto você arrasta.
- Botões e faders **esperam o mouse voltar** quando ele passa do fim do curso.
- O valor do parâmetro aparece parado, abaixo do controle, com o desenho dos avisos. As **dicas** surgem em meio segundo, e a do controle seguinte aparece na hora.
- As setas de *View*, *Side Chain* e dos visores funcionam. Em *View*, cada clique muda 1%.
- **Desfazer e Refazer**, na barra moderna e no botão direito de cada controle.
- Menus com uma letra só, do mesmo tamanho em todos. O texto escuro sobre fundo escuro foi corrigido, e as listas de controladores MIDI ficaram compactas.
- **Aviso de versão nova**, que pode ser desligado em *Avançado*.

**Presets**

- Menu reorganizado, com *Copiar*, *Colar*, *Salvar*, *Salvar como* e *Init* à mão, e as telas **Sobre** e **Ajuda**, com um manual completo em português e inglês.
- Os **presets de fábrica são arquivos** em `Documentos\ES3\Presets`: podem ser movidos, renomeados e editados, e o menu acompanha.
- **Preset padrão:** o som com que cada ES3 novo começa pode ser o seu.

**Programa independente**

- Janela **Áudio e MIDI** própria, com mais taxas de amostragem (22.050 a 192.000 Hz) e tamanhos de buffer, menores e maiores.
- Teclados MIDI novos já entram ligados.

**Instalador**

- **Termos de uso**, com uma caixa para marcar, em português e inglês.
- O **disco** aparece também no ES3 fixado na barra de tarefas e no Gerenciador de Tarefas de quem atualiza.

## 1.5.0

**Som**

- **Digiwaves do ES2:** arraste uma única vez a pasta ou o ZIP com as ondas (`.aif` ou `.wav`) para a janela. Elas viram as Digiwaves padrão
  do computador, e todo preset `.pst` passa a usar a onda certa, inclusive os que já tinham sido convertidos. Elas não acompanham o ES3,
  porque pertencem à Apple ([detalhes](DIGIWAVES.md)).
- **Aliasing refeito:** 0% ficou muito mais limpo, o ponto que antes era 80% virou o novo 50%, e daí em diante dá para acrescentar mais. Os
  graves que a versão 1.0.0 somava junto não existem no ES2 e foram retirados.
- **Qualidade Draft, Default e HQ:** menos processador, equilíbrio ou o som mais limpo. A música pode ser exportada sempre em HQ.
- O modo Default usa de 18% a 29% menos processador do que a versão 1.0.0, conforme o som ([medições](MOTOR-DE-AUDIO.md#desempenho-medido)).

**Tela**

- Tudo redesenhado para cair em pixels inteiros da tela: letras, trilhos e botões nítidos em qualquer tamanho, inclusive em 100%.
- Os filtros **giram** entre série e paralelo, com os botões no lugar certo em cada posição, e os osciladores desligados **se fecham**.
- **Skin escura**, com as cores do próprio painel, e **barra superior moderna**, no estilo do Logic atual.
- Botão **Avançado** com ajustes de som, aparência, mouse, idioma e pastas, e um medidor de processador.
- **Dicas** ao parar o mouse sobre um controle, e idioma **português ou inglês**.
- Clique no nome **es3** do painel para ver a versão, os criadores e a licença. Os avisos seguem o desenho do sintetizador.
- Logotipo novo: um disco.

**Presets**

- Menu reorganizado: os sons do ES3 ficam em **Factory Presets**, e cada pasta sua vira uma aba com o nome dela.
- O que você muda na pasta pelo Explorador aparece no ES3 sozinho.
- **Soundbanks:** criar, exportar e importar coleções em um arquivo só (`.es3bank`).
- **Salvar em `.pst`**, o formato do ES2. O arquivo foi conferido pelo próprio leitor do ES3; falta testar no Logic.

**Instalador**

- Tela de boas-vindas nova, com a imagem do sintetizador e a apresentação do projeto.
- Reconhece o ES3 instalado e pergunta se você quer **atualizar** ou **desinstalar**. Em português e inglês.

## 1.0.0

Primeira versão: três osciladores, dois filtros, Router, vetor, efeitos, 83 presets e conversão de presets `.pst` do ES2. Testada no FL Studio
pela equipe do projeto.
