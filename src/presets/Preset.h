// Presets do ES3 em texto puro (extensao .es3). Independente do JUCE, para ser testado isoladamente.
//
//   ES3 preset
//   format = 5
//   name = Nome do som
//   category = Baixos
//   origin = rx1           (de qual sintetizador o som foi convertido; so aparece nesses)
//   ui = rx1               (a UI que estava em uso quando o preset foi salvo; sem a linha, a do sintetizador de origem)
//   osc1_wave = 2.0
//   ...
//
// Linhas de parametros usam os IDs estaveis da tabela. Parametros ausentes ficam no valor padrao.
// Chaves desconhecidas (de uma versao futura, por exemplo) sao preservadas e gravadas de volta.
// Arquivos da versao 1.0.0 nao tem a linha "format"; ao serem lidos, o ajuste de Aliasing passa para a escala nova.
// Ate o formato 2 (versao 1.5.0), a posicao omitida no triangulo de mistura era o oscilador 1 sozinho; agora e o centro.
// Ate o formato 3 (versao 1.5.3), sem a linha "volume" vale -3 dB, e os botoes Cut estao em outra escala: ao ler, eles mudam de
// lugar para o corte ficar na mesma frequencia. Da 1.5.4 a 1.5.6 a linha "sound_character" dizia qual das duas escalas vale.
// Ate o formato 4 (versao 1.5.4), sem a linha "aliasing" vale 50%.
#pragma once

#include <array>
#include <string>
#include <utility>
#include <vector>

#include "../params/Parameters.h"

namespace es3
{

// De onde vem a Digiwave de um oscilador. Banco vazio = ondas nativas, e o parametro oscN_digiwave basta.
struct DigiwaveRef
{
    std::string bank;       // kEs2Bank, ou a pasta dentro de Documentos\ES3\Digiwaves
    std::string wave;       // nome da onda: continua valendo mesmo que a ordem dos arquivos mude
    bool operator== (const DigiwaveRef&) const = default;
};
constexpr const char* kEs2Bank = "es2";       // as 100 ondas do ES2, quando importadas pelo usuario

constexpr const char* kEs3Ui = "es3";         // em Preset::ui: convertido de outro sintetizador, mas salvo com a UI do ES3

struct Preset
{
    std::string name, category, author, comment;
    std::string englishName, englishComment;                    // so nos presets de fabrica
    std::string origin;                                         // SynthInfo::key do sintetizador de onde veio; vazio = feito no ES3
    std::string ui;                                             // SynthInfo::key da UI em uso ao salvar, ou kEs3Ui; vazio = a da origem
    Patch patch;
    std::array<DigiwaveRef, (size_t) kNumOscs> digiwaves;
    std::vector<std::pair<std::string, std::string>> unknown;
};

std::string writePreset (const Preset&, bool onlyChanged = false);

// Le um arquivo com um ou mais presets. Devolve lista vazia e preenche "error" se o texto nao for do ES3.
std::vector<Preset> readPresets (const std::string& text, std::string& error);

// Aliasing da versao 1.0.0 na escala atual: 80% virou 50%, e quem nunca mexeu fica no que foi o padrao ate a 1.5.4.
float aliasingFromVersion1 (float);

} // namespace es3
