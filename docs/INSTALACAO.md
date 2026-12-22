# Instalação

Para Windows 10 ou 11 de 64 bits. O mesmo texto, em versão curta, acompanha o programa (`LEIA-ME.txt`).

## 1. Baixar

Abra a [página da versão mais recente](https://github.com/gibranssauro/Software-de-M-sica-PtA/releases/latest) e, em **Assets**, clique
em **ES3-1.0.0-Instalador.exe**. Não é preciso ter conta no GitHub.

## 2. Extrair, se for o caso

O instalador é um arquivo único e não precisa ser extraído. Só extraia se você baixou um **.zip**: clique nele com o botão direito e
escolha *Extrair tudo*.

## 3. Executar o instalador

1. Abra o arquivo baixado.
2. Se aparecer **"O Windows protegeu o computador"**, clique em *Mais informações* e em *Executar assim mesmo*. O aviso existe porque o ES3
   não tem assinatura digital paga.
3. Aceite o pedido de permissão. Ela é necessária porque o FL Studio procura plugins VST3 em uma pasta do sistema.
4. Clique em *Avançar* até concluir.

São instalados:

| Arquivo | Pasta |
|---|---|
| o plugin | `C:\Program Files\Common Files\VST3\ES3.vst3` |
| o programa independente, as instruções e as licenças | `C:\Program Files\ES3` |

## 4. Abrir o FL Studio

Use a versão de 64 bits. Se ele já estava aberto, não precisa reiniciar.

## 5. Procurar os plugins

*Options* > *Manage plugins*. Deixe **Verify plugins** ligado e clique em **Find installed plugins** (em algumas versões, *Find more plugins*).

## 6. Encontrar o ES3

No Browser, à esquerda: *Plugin database* > *Installed* > *Generators* > *New* (ou *VST3*) > **ES3**.

## 7. Abrir o ES3

Arraste o ES3 para o Channel Rack, ou clique no **+** do Channel Rack e escolha-o na lista.

## 8. Tocar notas

Use o teclado MIDI, o teclado do computador (com *Typing keyboard to piano keyboard* ligado) ou escreva no Piano roll.

## 9. Conferir o som

O ES3 começa no som "Inicial". Clique no nome do preset, no alto da janela, para experimentar os outros.
Sem o FL Studio: abra **ES3** no menu Iniciar e clique no teclado da tela. Se não sair som, *Opções* > *Configurar áudio e MIDI…*.

## 10. Se algo der errado

| Problema | O que fazer |
|---|---|
| O ES3 não aparece no FL Studio | Confira se existe `C:\Program Files\Common Files\VST3\ES3.vst3`. Em *Manage plugins*, ligue *Rescan previously verified plugins* e *Rescan plugins with errors* e procure de novo |
| Aparece, mas não sai som | Veja se o canal está ligado a uma trilha do Mixer que não esteja muda; teste o som "Inicial" |
| Estalos | *Options* > *Audio settings*: aumente o *Buffer length*. No ES3, diminua *Voices* |
| "O ES3 está em uso" ao instalar | Salve o projeto, feche o FL Studio e o ES3 e clique em *Repetir* |
| O "Controle Inteligente de Aplicativos" bloqueou | Esse recurso do Windows 11 bloqueia programas sem assinatura e não aceita exceções. Desligá-lo vale para o computador inteiro e reduz a proteção; a decisão é sua |

## 11. Atualizar e desinstalar

- **Atualizar:** feche o FL Studio e execute o instalador novo por cima. Projetos e presets continuam no lugar.
- **Desinstalar:** *Configurações* > *Aplicativos* > *ES3* > *Desinstalar*. O programa pergunta se deve apagar os seus presets, que ficam em
  `Documentos\ES3`.

## Sem o instalador

Baixe **ES3-1.0.0-Portatil.zip**, extraia e copie `ES3.vst3` para `C:\Program Files\Common Files\VST3`. O `ES3.exe` funciona de qualquer pasta.

## Presets do ES2

Veja [PRESETS.md](PRESETS.md#presets-originais-do-es2-pst).
