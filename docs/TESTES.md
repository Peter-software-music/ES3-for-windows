# Testes

Os resultados **não são escritos à mão**. Cada compilação no Windows gera um `RELATORIO-DE-TESTES.html` com base nos registros gravados
pelos próprios testes; ele acompanha cada versão em *Releases*. Sem todos os testes aprovados, não há versão.

## O que é testado

| Grupo | Onde | Exemplos |
|---|---|---|
| Motor | `tests/*Tests.cpp` | afinação, formas de onda, aliasing, sync, ring, FM, mistura, envelopes, filtros, LFOs, Router, vetor, efeitos, polifonia, roubo de vozes, MIDI |
| Presets | `PresetTests`, `FactoryTests` | gravar e ler, arquivos danificados, conversão de `.pst` nas três variantes, RND, volume dos presets de fábrica |
| Plugin | `PluginTests` | estado, automação, taxas e blocos, side chain, nenhuma alocação de memória no thread de áudio, importação de pastas |
| Interface | `InterfaceTests` | cada parâmetro movido com um mouse simulado e conferido na tela, arrastar arquivos, abrir e fechar durante o som |
| Hospedeiro | `HostTest` | carrega o `ES3.vst3` pronto como um programa de música faria: notas, automação, salvar e reabrir, sessão longa. Fotografa a tela do Windows e reprova se a janela do plugin não aparecer desenhada |
| pluginval | ferramenta da Tracktion | rigor 10, o máximo |
| Instalador | `tools/testar-windows.ps1` | instalar por cima de uma versão antiga, usar, recusar com o programa aberto, atualizar, remover sem deixar restos |
| Medições | `es3_measure` | números de afinação, aliasing, filtros e processador |

Os arquivos `.pst` dos testes são gerados pelo próprio teste, com valores inventados.

## O que não foi testado

- **Dentro do FL Studio.** O FL Studio é pago e não existe no servidor de testes. O que foi verificado é o mesmo VST3 no pluginval e em um
  hospedeiro próprio, no Windows. A primeira execução no FL Studio será a sua.
- Em outros programas de música.
- De ouvido, contra um ES2 real.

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
