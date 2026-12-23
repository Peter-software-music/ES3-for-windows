// Le ondas de ciclo unico (WAV ou AIFF) para usar como Digiwaves. Independente do JUCE.
//
// As Digiwaves originais do ES2 sao da Apple e nao acompanham o ES3. Quando o usuario importa as que possui, elas sao
// reconhecidas pelos nomes (sine, glas1, glas2...) e postas na ordem do ES2, para que os presets ".pst", que guardam
// so o numero da onda, toquem a onda certa. Enquanto nao forem importadas, cada numero usa a onda nativa mais parecida.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "Digiwaves.h"

namespace es3
{

const std::array<const char*, (size_t) kNumDigiwaves>& es2DigiwaveNames();        // na ordem do ES2
int es2DigiwaveNumber (const std::string& name);                                  // 0 a 99, ou -1; aceita nome de arquivo
int nativeForEs2 (int es2Number);                                                 // onda nativa mais parecida (0 a 99)
int es2ForNative (int nativeNumber);                                              // o contrario, para gravar em .pst

// Arquivos das ondas basicas dos osciladores (senoide, triangulo, dente de serra, quadrada e pulso), reconhecidos pelo
// nome: "saw.wav", "ES2 Sawtooth.aif", "01 Triangle.wav"... Devolve a posicao em BasicWave, ou -1. "saw1", "sqr1" e outros
// nomes de Digiwaves do ES2 nao contam; "sine" serve aos dois, e quem le a pasta decide pelo que ha em volta.
int basicWaveNumber (const std::string& name);

// Um unico ciclo tem no maximo este tamanho; o que passa disso e uma gravacao comum, nao uma onda.
constexpr size_t kMaxCycleLength = 16384;

struct WaveFile
{
    std::vector<float> samples;         // canal esquerdo
    double sampleRate = 44100.0;
};

bool readWaveFile (const std::uint8_t* data, size_t size, WaveFile& out, std::string& error);

// Decompoe o ciclo em harmonicos.
bool analyseWave (const WaveFile&, const std::string& name, DigiwaveSource& out, std::string& error);

// Ha ondas do ES2 suficientes nesta lista de nomes de arquivos?
bool looksLikeEs2Set (const std::vector<std::string>& names);

// Poe as ondas na ordem do ES2; as que faltam sao cobertas pela nativa mais parecida. Devolve quantas faltavam.
int arrangeAsEs2 (std::vector<DigiwaveSource>&);

} // namespace es3
