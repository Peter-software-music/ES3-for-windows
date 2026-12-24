// Os outros sintetizadores da mesma familia: ES1, ES M, ES P, ES E e EFM1. Cada um e descrito por uma tabela com os controles
// dele: onde o valor fica no arquivo .pst, a faixa e como ele se escreve nos parametros do ES3 (e se le de volta).
//
// Os nomes, as faixas e a posicao dos valores vem de projetos abertos que leram arquivos do Logic (docs/PRESETS.md). O que
// cada valor faz no som foi deduzido da documentacao publica; nada foi comparado com os sintetizadores originais.
#pragma once

#include <functional>

#include "Es2Import.h"

namespace es3
{

enum class Synth { Es3, Es2, Es1, EsM, EsP, EsE, Efm1, Count };
constexpr int kNumSynths = (int) Synth::Count;

struct SynthInfo { const char* name; const char* key; std::uint32_t plugin; int values; };       // key: como fica gravado nos presets
const SynthInfo& synthInfo (Synth);
Synth synthFromKey (const std::string&);                // Es3 se vazio ou desconhecido
Synth synthFromPlugin (std::uint32_t);                  // Count se nao for da familia
Synth synthFromName (const std::string&);               // nome de pasta ou de arquivo: "ES1 Waves", "es m", "ESP_saw.wav"...; Count se nenhum

enum class Reading { Percent, Time, Decibels, Cents, Semitones, BendDown, Hertz, Rate, Number, Fraction, Signed, Pulse, Choice };

struct FamilyControl
{
    const char* name;
    int position;                                       // no arquivo; -1: so existe no ES3
    float min, max, start;                              // na escala do sintetizador de origem
    Reading reading;
    float weight, likeness;                             // peso no som e quanto do comportamento e reproduzido, de 0 a 1
    std::function<void (Patch&, float)> set;
    std::function<float (const Patch&)> get;
    std::vector<const char*> choices {};                // nomes das opcoes, a partir de min
    float skew = 1.0f;                                  // curva do botao: posicao = proporcao ^ skew (dos dois lados do zero, se houver)

    float place (float value) const;                    // valor -> 0 a 1, para desenhar
    float valueAt (float place) const;
    std::string text (float value) const;
    bool isStepped() const                              { return reading == Reading::Choice || reading == Reading::Semitones || reading == Reading::BendDown; }
};
const std::vector<FamilyControl>& familyControls (Synth);                 // vazio para o ES3 e o ES2
const FamilyControl* familyControl (Synth, const std::string& name);

Patch familyStart (Synth);                              // o ES3 montado como o outro sintetizador, com os valores iniciais dele
int familyLikeness (Synth);                             // 0 a 100: estimativa feita com a tabela, nao com medidas

// Qualquer .pst da familia, inclusive do ES2.
bool convertPst (const PstFile&, const std::string& name, Es2Import& out, std::string& error);

} // namespace es3
