// Presets do ES3 em texto puro (extensao .es3). Independente do JUCE, para ser testado isoladamente.
//
//   ES3 preset
//   name = Nome do som
//   category = Baixos
//   osc1_wave = 2.0
//   ...
//
// Linhas de parametros usam os IDs estaveis da tabela. Parametros ausentes ficam no valor padrao.
// Chaves desconhecidas (de uma versao futura, por exemplo) sao preservadas e gravadas de volta.
#pragma once

#include <string>
#include <utility>
#include <vector>

#include "../params/Parameters.h"

namespace es3
{

struct Preset
{
    std::string name, category, author, comment;
    Patch patch;
    std::vector<std::pair<std::string, std::string>> unknown;
};

std::string writePreset (const Preset&, bool onlyChanged = false);

// Le um arquivo com um ou mais presets. Devolve lista vazia e preenche "error" se o texto nao for do ES3.
std::vector<Preset> readPresets (const std::string& text, std::string& error);

} // namespace es3
