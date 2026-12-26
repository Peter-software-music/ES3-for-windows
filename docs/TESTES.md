# Testes

Os resultados **não são escritos à mão**. Cada compilação no Windows gera um `RELATORIO-DE-TESTES.html` com base nos registros gravados
pelos próprios testes; ele acompanha cada versão em *Releases*. Sem todos os testes aprovados, não há versão.

## O que é testado

| Grupo | Onde | Exemplos |
|---|---|---|
| Motor | `tests/*Tests.cpp` | afinação, formas de onda, aliasing, sync, ring, FM, mistura, envelopes, filtros, LFOs, Router, vetor, efeitos, polifonia, roubo de vozes, MIDI |
| Qualidade | `QualityTests` | Draft, Default e HQ com a mesma afinação, o mesmo nível e o mesmo timbre; troca sem estalo; som igual em qualquer tamanho de bloco |
| Macros | `MacroTests` | alcance de cada macro, centro sem efeito, limites, gravação em `.pst` |
| Presets | `PresetTests`, `FactoryTests` | gravar e ler, arquivos danificados, conversão de `.pst` nas três variantes, ida e volta em `.pst`, RND, volume dos presets de fábrica |
| Caráter do som | `CharacterTests` | curva do Cut, *shelf* da ressonância plano de 8,5 a 20 kHz e só com o Cut no máximo, os formatos de *Banda*, Drive, Distortion Hard, brilho das ondas, velocity; presets com o som da 1.5.3 mantêm o corte e o volume |
| Outros sintetizadores | `FamilyTests` | `.pst` RX1, RXM, RXP, RXE e RFM2: cada controle lido e gravado, arquivos com menos valores (versões antigas do Logic), arquivos danificados |
| Digiwaves | `DigiwaveTests` | WAV e AIFF em todos os formatos, arquivos recusados, reconhecimento do conjunto do ES2, ondas básicas |
| Pastas e bancos | `LibraryTests` | menu de presets, soundbanks, ZIP, mudanças feitas no Explorador, ondas importadas depois do `.pst`, onda ausente, Digiwaves nativas trocadas, apagadas e restauradas; pastas apagadas, movidas e renomeadas que não voltam em uma atualização nem depois de desinstalar |
| Plugin | `PluginTests` | estado, projetos da versão 1.0.0, automação, taxas e blocos, side chain, nenhuma alocação de memória no thread de áudio |
| Interface | `InterfaceTests` | cada parâmetro movido com um mouse simulado e conferido na tela; arrasto além do curso, menus, manual, avisos, desfazer, giro dos filtros, nitidez, as três skins, as telas do RX1, RXM, RXP, RXE e RFM2 e a escolha delas, barras, idiomas, dicas, arrastar arquivos; versão nova que sai com o ES3 aberto; lista de mudanças; relato de problemas |
| Programa independente | `StandaloneTests` | página de áudio e MIDI, taxas e tamanhos de buffer com uma placa de mentira, falhas no som, teclados MIDI |
| Hospedeiro | `HostTest` | carrega o `ES3.vst3` pronto como um programa de música faria: notas, automação, salvar e reabrir, sessão longa. Fotografa a tela do Windows e reprova se a janela do plugin não aparecer desenhada |
| pluginval | ferramenta da Tracktion | rigor 10, o máximo |
| Instalador | `tools/testar-windows.ps1` | as telas do assistente, clicadas uma a uma, com os termos de uso; atualizar da 1.0.0 para a versão nova, com o ES3 fixado na barra de tarefas e o ícone trocado; recusar com o programa aberto; desinstalar pelo próprio instalador, guardando os presets; remover sem deixar restos |
| Medições | `es3_measure` | números de afinação, aliasing, filtros e processador |

Os arquivos `.pst` e as ondas dos testes são gerados pelo próprio teste, com valores inventados. O instalador da 1.0.0 usado na atualização é
montado com o roteiro original daquela versão e arquivos de mentira.

## Conferência com arquivos reais

As Digiwaves do ES2 e os presets `.pst` usados aqui não acompanham o projeto, por isso esta conferência é feita à parte, em Linux, e não entra
no relatório automático. Na 1.5.0, com a janela aberta e pelo mesmo caminho de quem usa (arrastar para o ES3):

| Passo | Resultado |
|---|---|
| Converter 257 presets `.pst` antes de importar as ondas | todos convertidos; os osciladores ficam à espera da onda do ES2 |
| Importar o ZIP com as 100 Digiwaves em `.aif` | todas reconhecidas, em meio segundo |
| Abrir cada preset e comparar a onda com o número gravado no `.pst` | 765 osciladores conferidos, nenhuma onda errada |
| Tocar cada preset | nenhum mudo, nenhum com som inválido |
| Comparar cada onda com o arquivo original | a onda passa por todas as amostras do arquivo (diferença abaixo de −50 dB) |

Na 1.5.6, com 261 presets RX1, RXM, RXP, RXE e RFM2 reais, de um Logic antigo: todos abriram, todos os valores ficaram dentro das faixas do ES3 e todos produziram som,
sem nenhum inválido.

## O que não foi testado

- **As versões 1.5 dentro do FL Studio, por aqui.** O FL Studio é pago e não existe no servidor de testes. A versão 1.0.0 foi testada nele pela equipe
  do projeto e funcionou. O que é verificado em cada versão é o mesmo VST3 no pluginval e em um hospedeiro próprio, no Windows.
- **A página de áudio e MIDI com uma placa de som real.** O servidor de testes não tem uma; as trocas foram testadas com uma placa de mentira.
- Em outros programas de música.
- **No Logic:** os arquivos `.pst` gravados pelo ES3 só foram conferidos pelo leitor do próprio ES3.
- Medição lado a lado com um ES2 real. As comparações do Aliasing, do filtro e do Drive com o Logic Platinum 5.5 foram feitas de ouvido pela equipe do projeto.
- O som dos presets RX1, RXM, RXP, RXE e RFM2 ao lado do original: a conversão foi conferida, a semelhança de ouvido, não.
- O envio de um relato até o fim: a página do GitHub é aberta com o texto pronto, mas nenhum relato de teste foi publicado.

## Rodar no seu computador

```
ctest --test-dir build -C Release --output-on-failure
```

Um teste isolado: `es3_core_tests "[filtros]"`. As etiquetas aparecem com `--list-tags`.

### Erros de memória

No Linux, os mesmos testes podem rodar com os detectores do compilador, que acusam leitura fora dos limites, memória usada depois de
liberada e comportamento indefinido:

```
cmake -B build-asan -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=undefined -D_GLIBCXX_ASSERTIONS -O1"
cmake --build build-asan --target es3_core_tests es3_plugin_tests
./build-asan/tests/es3_core_tests
```

Para dividir os testes em partes (`--shard-count`), passe a mesma `--rng-seed` a todas. Sem isso cada parte sorteia outra ordem e alguns
testes ficam de fora.
