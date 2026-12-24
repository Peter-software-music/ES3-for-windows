# Digiwaves

As *Digiwaves* são ondas digitais curtas que os osciladores podem tocar no lugar das ondas clássicas. O ES2 tem 100. O ES3 tem **100 ondas
próprias** e aceita as que você importar, inclusive as do ES2.

## Por que as do ES2 não vêm junto

Elas pertencem à Apple. Mesmo que os arquivos circulem em fóruns, incluí-los no instalador ou no repositório seria distribuir material dela
sem autorização, e poria em risco o projeto e quem o publica. Por isso o ES3 lê os arquivos que você já tem, no seu computador, e não os
envia a lugar nenhum.

O resultado para quem toca é o mesmo: depois de importar **uma única vez**, elas passam a ser as Digiwaves padrão.

## Como importar

1. Arraste a pasta ou o ZIP com as ondas para a janela do ES3. Também serve o menu da Digiwave ou a tela *Avançado* > *Importar pasta…*
2. O ES3 reconhece as ondas do ES2 pelos nomes dos arquivos (`sine`, `glas1`, `bell3`…) e avisa quando terminar.

Não é preciso converter nada: `.aif` e `.wav` servem. A partir daí, neste computador:

- sons novos começam com as Digiwaves do ES2;
- **todo preset `.pst` usa a onda certa**, inclusive os que já tinham sido convertidos antes;
- projetos e presets que usam ondas nativas do ES3 continuam iguais.

## As ondas básicas

Senoide, triângulo, dente de serra, quadrada e pulso também podem ser as suas. Importe, do mesmo jeito, arquivos com estes nomes:

| Arquivo | Substitui |
|---|---|
| `sine` | a senoide |
| `triangle` ou `tri` | o triângulo |
| `saw` ou `sawtooth` | a dente de serra |
| `square` ou `sqr` | a quadrada |
| `pulse` | o pulso do oscilador 1 |

- Maiúsculas, espaços, números e palavras como *osc* ou *wave* em volta do nome não atrapalham: `ES2 Osc1 Square Wave.aif` também serve.
- Elas **não aparecem** na lista de Digiwaves: o ES3 passa a tocá-las no lugar das próprias, em todos os sons.
- Não é preciso ter as cinco. As que faltarem continuam sendo as do ES3.
- Para voltar às do ES3 sem apagar nada: *Avançado* > *Ondas dos osciladores* > *ES3*.
- O conjunto de Digiwaves do ES2 também tem uma onda `sine`. Junto dele, ela é a Digiwave 1.

### Ondas por sintetizador

Se você tem as ondas do ES1, ES M, ES P, ES E ou EFM1, ponha cada conjunto em uma pasta com o nome dele (`ES1`, `ES M`, `ES P`, `ES E`, `EFM1`), com os mesmos nomes de
arquivo da tabela acima, e importe. O nome também pode estar no arquivo: `ES1 saw.wav`. Pastas ou arquivos sem nenhum desses nomes valem como do ES2.

*Avançado* > *Ondas dos osciladores* escolhe o que tocar:

| Opção | O que toca |
|---|---|
| **Automático** | as ondas do sintetizador de onde veio o preset; se faltarem, as do ES3 |
| **ES3** | sempre as próprias |
| **ES2, ES1, ES M, ES P, ES E, EFM1** | sempre as desse sintetizador. A opção fica disponível quando as ondas dele estão importadas |

## Como escolher uma onda

Clique no **nome da onda**, no oscilador. O menu tem duas abas:

| Aba | Conteúdo |
|---|---|
| **Nativas do ES3** | as 100 ondas próprias, e o que você puser na pasta delas |
| **Importadas** | as suas, organizadas como na pasta |

Arrastar o nome para cima ou para baixo percorre as ondas da mesma pasta.

## A pasta no Windows

As ondas ficam em `Documentos\ES3\Digiwaves` (*Mostrar a pasta das Digiwaves*, no menu do nome da onda). O menu acompanha o Explorador: criar, renomear e
apagar pastas ou arquivos muda o que aparece no ES3 em cerca de dois segundos.

### As nativas também são arquivos

As 100 ondas próprias ficam na pasta `Digiwaves do ES3` (`ES3 Digiwaves` quando o idioma é inglês), em `.wav`, e são suas para mexer:

- **trocar** o conteúdo de um arquivo muda o som de quem usa aquela onda;
- **apagar** tira a onda do menu. Os presets que a usam continuam tocando, com a original de dentro do programa;
- **renomear ou acrescentar** cria uma onda nova na mesma aba; **mover** para outra pasta a leva para a aba dessa pasta.

O ES3 as grava uma vez e não desfaz o que você mudou, nem ao atualizar. *Restaurar as Digiwaves nativas*, no menu do nome da onda, devolve as que foram apagadas ou alteradas.

### As importadas

- As ondas do ES2 são reconhecidas em qualquer pasta; renomear a pasta não atrapalha. Renomear os **arquivos**, sim.
- Para as outras ondas, o preset guarda a pasta e o nome. Se elas mudarem de lugar, o ES3 toca uma onda nativa parecida no lugar e mostra
  o aviso no menu. O nome continua guardado, e o som volta quando a onda voltar.
- Presets que usam ondas importadas precisam das mesmas ondas no outro computador.

## Que arquivos servem

- WAV ou AIFF, mono ou estéreo (usa o canal esquerdo), com um **único ciclo** da onda e até 16 384 amostras. Gravações comuns são recusadas,
  com explicação.
- O ES3 analisa o ciclo e guarda os 128 primeiros harmônicos, para tocar sem chiado em qualquer nota.
- O volume é ajustado pela mesma regra das ondas nativas, porque o volume relativo que o ES2 dá a cada onda não é conhecido.

## Presets do ES2 sem as ondas importadas

O `.pst` guarda só o número da onda. Enquanto as originais não estão no computador, o ES3 usa a **onda nativa mais parecida** e avisa na
descrição do preset.
