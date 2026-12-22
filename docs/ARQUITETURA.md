# Arquitetura

```
src/params    tabela única de parâmetros (IDs, faixas, textos, conversões) — sem JUCE
src/dsp       motor de áudio — sem JUCE, sem alocação de memória no thread de áudio
src/presets   leitura e gravação de presets — sem JUCE
src/plugin    ponte com o host: processador JUCE, estado, MIDI
src/ui        interface desenhada por código
tests         testes automatizados (núcleo, plugin e plugin compilado carregado como em um host)
presets       presets de fábrica em texto
installer     instalador do Windows
scripts       ferramentas de empacotamento e relatórios
```

O motor (`es3_core`) é uma biblioteca separada, que pode ser compilada e testada sem o JUCE.
A interface e o host nunca acessam o motor: ambos alteram parâmetros atômicos, copiados pelo
thread de áudio no início de cada bloco.
