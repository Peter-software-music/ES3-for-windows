// Traduz um preset do ES2 (.pst) para os parametros do ES3.
//
// A Apple nao publica a ordem dos parametros. O mapa usado aqui foi montado comparando projetos abertos que mediram
// parte dele no Logic, a documentacao dos presets de tutorial e estatisticas de 257 arquivos publicos; a lista
// completa, com o grau de certeza de cada item, esta em docs/PRESETS.md. Nenhum preset da Apple acompanha o ES3.
#pragma once

#include "Preset.h"
#include "PstReader.h"

namespace es3
{

struct Es2Import
{
    Preset preset;
    std::vector<std::string> notes;     // o que e aproximado, deduzido ou ficou de fora (texto para o usuario)
};

// "name" e o nome dado ao preset (normalmente, o do arquivo).
bool convertEs2 (const PstFile&, const std::string& name, Es2Import& out, std::string& error);

// Nome do parametro "n" do ES2 (posicao n + 1 do arquivo); vazio se desconhecido.
std::string es2ParameterName (int n);

} // namespace es3
