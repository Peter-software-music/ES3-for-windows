# Compilação

**Você não precisa compilar para usar o ES3**: baixe o instalador pronto ([INSTALACAO.md](INSTALACAO.md)). Este documento é para
quem quiser modificar o programa.

## Automática, no GitHub

O arquivo `.github/workflows/windows.yml` faz tudo em um Windows do GitHub, a cada envio de código:

1. baixa o ES3, o JUCE 9.0.7 e o Catch2 3.16.1 em versões fixas;
2. compila o VST3 e o programa independente com o Visual Studio, em 64 bits e com o runtime embutido;
3. roda os testes, as medições e as fotos da interface;
4. monta o instalador e o pacote portátil;
5. valida o VST3 com o pluginval 1.0.4, rigor 10;
6. **instala de verdade**, testa, atualiza e remove;
7. gera o relatório a partir dos registros dos testes;
8. publica o pacote em *Actions* > execução > *Artifacts* > `ES3-Windows`.

Com `[publicar]` na mensagem do commit, o passo final também cria um rascunho na página *Releases*. Se qualquer teste falhar, nada é
publicado.

## No seu computador

É preciso ter Windows 10 ou 11, Visual Studio 2022 com "Desenvolvimento para desktop com C++", CMake 3.22 ou mais novo e Git.

```
git clone https://github.com/gibranssauro/Software-de-M-sica-PtA.git
cd Software-de-M-sica-PtA
cmake -B build -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

O VST3 fica em `build/ES3_artefacts/Release/VST3` e o programa em `build/ES3_artefacts/Release/Standalone`.

| Opção | Para que serve |
|---|---|
| `-DES3_BUILD_PLUGIN=OFF` | compila só o motor e os testes dele, sem o JUCE |
| `-DES3_BUILD_TESTS=OFF` | sem testes nem ferramentas |
| `-DES3_JUCE_PATH=…`, `-DES3_CATCH2_PATH=…` | usa cópias locais em vez de baixar |

O projeto também compila no Linux, onde o desenvolvimento foi feito, mas só a versão para Windows é empacotada.

## Nova versão

1. Mude o número em `CMakeLists.txt` (`project(ES3 VERSION …)`).
2. Envie com `[publicar]` na mensagem.
3. Confira o rascunho em *Releases* e clique em *Publish release*.
