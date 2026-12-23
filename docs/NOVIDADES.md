# Novidades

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
