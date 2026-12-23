# Compilação

**Você não precisa compilar para usar o ES3**: baixe o instalador pronto ([INSTALACAO.md](INSTALACAO.md)). Este documento é para
quem quiser modificar o programa.

## Automática, no GitHub

O arquivo `.github/workflows/windows.yml` faz tudo em um Windows do GitHub, a cada envio de código:

1. baixa o ES3, o JUCE 9.0.7, o FreeType 2.13.3 e o Catch2 3.16.1 em versões fixas;
2. compila o VST3 e o programa independente com o Visual Studio, em 64 bits e com o runtime embutido;
3. roda os testes, as medições e as fotos da interface;
4. monta o instalador e o pacote portátil;
5. valida o VST3 com o pluginval 1.0.4, rigor 10;
6. **instala de verdade**, testa, atualiza (inclusive a partir da 1.0.0) e remove;
7. gera o relatório a partir dos registros dos testes;
8. guarda o pacote em *Actions* > execução > *Artifacts* > `ES3-Windows`;
9. no ramo principal, **publica a versão** na página *Releases*, se ela ainda não existir ([Nova versão](#nova-versão)).

Nada é publicado se um teste falhar, nem a partir de outros ramos: eles servem para experimentar. Com `[fotos]` na mensagem do commit, as fotos da
tela do Windows também aparecem no registro da execução.

## No seu computador

É preciso ter Windows 10 ou 11, Visual Studio 2022 com "Desenvolvimento para desktop com C++", CMake 3.22 ou mais novo e Git.

```
git clone https://github.com/Peter-software-music/ES3-for-windows.git
cd ES3-for-windows
cmake -B build -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

O VST3 fica em `build/ES3_artefacts/Release/VST3` e o programa em `build/ES3_artefacts/Release/Standalone`.

| Opção | Para que serve |
|---|---|
| `-DES3_BUILD_PLUGIN=OFF` | compila só o motor e os testes dele, sem o JUCE |
| `-DES3_BUILD_TESTS=OFF` | sem testes nem ferramentas |
| `-DES3_JUCE_PATH=…`, `-DES3_CATCH2_PATH=…`, `-DES3_FREETYPE_PATH=…` | usa cópias locais em vez de baixar |

O projeto também compila no Linux, onde o desenvolvimento foi feito, mas só a versão para Windows é empacotada. No Linux é usado o FreeType do
sistema.

O ícone e as imagens do instalador são desenhados pelo próprio ES3. Se a aparência mudar, gere-os de novo:

```
es3_snapshot --desenhos resources
```

## Nova versão

1. Mude o número em `CMakeLists.txt` (`project(ES3 VERSION …)`) e acrescente uma seção no alto de [NOVIDADES.md](NOVIDADES.md): ela vira o texto
   da página da versão.
2. Envie para o ramo principal. O GitHub compila, testa e publica sozinho. Quem usa o ES3 recebe o aviso de versão nova.

Uma versão já publicada nunca é trocada: um envio que não muda o número é só compilado e testado. Para repetir uma execução que falhou por um motivo
passageiro, use *Actions* > *Windows* > *Run workflow*.
