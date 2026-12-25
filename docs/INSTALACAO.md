# Instalação

Para Windows 10 ou 11 de 64 bits. O mesmo texto, em versão curta, acompanha o programa (`LEIA-ME.txt`, e `READ-ME.txt` em inglês).

## 1. Baixar

Abra a [página da versão mais recente](https://github.com/Peter-software-music/ES3-for-windows/releases/latest) e, em **Assets**, clique
no arquivo que termina em **-Instalador.exe**. Não é preciso ter conta no GitHub.

O ES3 é gratuito. Se alguém cobrou por ele, peça o dinheiro de volta.

## 2. Extrair, se for o caso

O instalador é um arquivo único e não precisa ser extraído. Só extraia se você baixou um **.zip**: clique nele com o botão direito e
escolha *Extrair tudo*.

## 3. Executar o instalador

1. Abra o arquivo baixado.
2. Se aparecer **"O Windows protegeu o computador"**, clique em *Mais informações* e em *Executar assim mesmo*. O aviso existe porque o ES3
   não tem assinatura digital paga.
3. Aceite o pedido de permissão. Ela é necessária porque o FL Studio procura plugins VST3 em uma pasta do sistema.
4. Escolha o idioma do instalador: português ou inglês.
5. Leia a apresentação e clique em *Avançar*. Se já houver um ES3 no computador, uma página pergunta o que fazer; deixe marcada a opção
   de atualizar.
6. Leia os **termos de uso** e marque a caixa no fim da página. Sem ela, o botão *Avançar* fica apagado.
7. Continue até *Concluir*.

São instalados:

| Arquivo | Pasta |
|---|---|
| o plugin | `C:\Program Files\Common Files\VST3\ES3.vst3` |
| o programa independente, as instruções, os termos de uso e as licenças | `C:\Program Files\ES3` |

Seus presets e Digiwaves ficam em `Documentos\ES3`, que o instalador não altera. Na primeira abertura, o ES3 grava ali os presets de fábrica.

## 4. Abrir o FL Studio

Use a versão de 64 bits. Se você está **atualizando**, feche o FL Studio antes de instalar.

## 5. Procurar os plugins

*Options* > *Manage plugins*. Deixe **Verify plugins** ligado e clique em **Find installed plugins** (em algumas versões, *Find more plugins*).

## 6. Encontrar o ES3

No Browser, à esquerda: *Plugin database* > *Installed* > *Generators* > *New* (ou *VST3*) > **ES3**.

## 7. Abrir o ES3

Arraste o ES3 para o Channel Rack, ou clique no **+** do Channel Rack e escolha-o na lista.

## 8. Tocar notas

Use o teclado MIDI, o teclado do computador (com *Typing keyboard to piano keyboard* ligado) ou escreva no Piano roll.

## 9. Conferir o som

O ES3 começa no som "Inicial". Clique no nome do preset, no alto da janela, e abra *Factory presets 1* para experimentar os outros.
No fim do mesmo menu, *Ajuda* abre o manual.

Sem o FL Studio: abra **ES3** no menu Iniciar e clique no teclado da tela. Se não sair som, clique em *Áudio e MIDI*, na barra de título.

## 10. Se algo der errado

| Problema | O que fazer |
|---|---|
| O ES3 não aparece no FL Studio | Confira se existe `C:\Program Files\Common Files\VST3\ES3.vst3`. Em *Manage plugins*, ligue *Rescan previously verified plugins* e *Rescan plugins with errors* e procure de novo |
| Aparece, mas não sai som | Veja se o canal está ligado a uma trilha do Mixer que não esteja muda; teste o som "Inicial" |
| Estalos | *Options* > *Audio settings*: aumente o *Buffer length*. No ES3, diminua *Voices* ou escolha a qualidade **Draft** em *Avançado* |
| O FL Studio ainda mostra a versão antiga | Feche o FL Studio, abra de novo e procure os plugins outra vez |
| "O ES3 está em uso" ao instalar | Salve o projeto, feche o FL Studio e o ES3 e clique em *Repetir* |
| Outro problema | No ES3, clique no nome do preset > *Relatar um problema…*. A página monta o relato e o leva ao GitHub |
| O "Controle Inteligente de Aplicativos" bloqueou | Esse recurso do Windows 11 bloqueia programas sem assinatura e não aceita exceções. Desligá-lo vale para o computador inteiro e reduz a proteção; a decisão é sua |

## 11. Atualizar e desinstalar

- **Atualizar:** o ES3 avisa quando há uma versão nova. Feche o FL Studio e execute o instalador dela. Ele reconhece o ES3 instalado e o substitui; não é preciso desinstalar antes.
  Projetos, presets e Digiwaves continuam no lugar, com as pastas como você as organizou. Na primeira abertura, o ES3 mostra a lista do que mudou.
- **Desinstalar:** execute o mesmo instalador e escolha *Desinstalar o ES3*, ou use *Configurações* > *Aplicativos* > *ES3* > *Desinstalar*.
  O programa pergunta se deve apagar também os seus presets, soundbanks e Digiwaves. A resposta padrão é guardar tudo.

## Sem o instalador

Baixe o arquivo que termina em **-Portatil.zip**, extraia e copie `ES3.vst3` para `C:\Program Files\Common Files\VST3`. O `ES3.exe` funciona de qualquer pasta.

## Presets e Digiwaves do ES2

Veja [PRESETS.md](PRESETS.md#presets-originais-do-es2-pst) e [DIGIWAVES.md](DIGIWAVES.md).
