# Novidades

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
