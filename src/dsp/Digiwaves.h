// "Digiwaves": formas de onda digitais de ciclo unico, organizadas em bancos de ate 100 ondas.
// O banco nativo e proprio do ES3 e gerado matematicamente. As Digiwaves originais do ES2 sao amostras da Apple e
// NAO acompanham o programa; quem as possui pode importa-las, e cada pasta importada vira outro banco.
#pragma once

#include <array>
#include <string>
#include <vector>

#include "../params/Parameters.h"
#include "MathUtils.h"

namespace es3
{

const std::array<std::string, (size_t) kNumDigiwaves>& digiwaveNames();   // nomes do banco nativo, ate 5 letras

constexpr int kDigiHarmonics = 128;

struct DigiwaveSource                       // um ciclo descrito pelos harmonicos
{
    std::string name;
    std::array<double, (size_t) kDigiHarmonics + 1> c {}, s {};      // cosseno e seno de cada harmonico
    int harmonics = kDigiHarmonics;         // quantos o ciclo original tinha
};

// Interpolacao cubica (Hermite de quatro pontos) entre t[1] e t[2].
ES3_INLINE float hermite (const float* t, float f)
{
    const float c1 = 0.5f * (t[2] - t[0]);
    const float c2 = t[0] - 2.5f * t[1] + 2.0f * t[2] - 0.5f * t[3];
    const float c3 = 0.5f * (t[3] - t[0]) + 1.5f * (t[1] - t[2]);
    return ((c3 * f + c2) * f + c1) * f + t[1];
}

const std::vector<DigiwaveSource>& nativeDigiwaves();        // as 100 ondas proprias do ES3

class DigiwaveBank
{
public:
    static constexpr int kMaxHarmonics = kDigiHarmonics;
    static constexpr int kTableSize = 1024;
    static constexpr int kNumMips = 15;     // duas tabelas por oitava

    explicit DigiwaveBank (const std::vector<DigiwaveSource>&);      // usa as primeiras 100; nunca no thread de audio
    static const DigiwaveBank& native();    // construido na primeira chamada

    int count() const                          { return (int) names.size(); }
    const std::string& name (int wave) const   { return names[(size_t) wave]; }

    // Maior tabela cujo harmonico mais agudo nao passa de "limit" (fracao da taxa de amostragem).
    static int mipFor (double cyclesPerSample, float limit);

    float sample (int wave, int mip, double phase) const
    {
        const auto& m = mips[(size_t) mip];
        const double x = phase * (double) m.size;
        const int i = std::min ((int) x, m.size - 1);
        return hermite (data.data() + (size_t) wave * stride + m.offset + i, (float) (x - (double) i));     // o primeiro e o ponto anterior
    }

    float peakPhase (int wave) const { return peaks[(size_t) wave]; }   // fase do ponto mais alto
    bool isSine (int wave) const     { return sines[(size_t) wave] != 0; }   // so o fundamental: nada dobraria com o Aliasing

private:
    struct Mip { size_t offset = 0; int size = 0, harmonics = 0; };
    static const std::array<Mip, (size_t) kNumMips>& mipLayout();
    std::array<Mip, (size_t) kNumMips> mips;
    size_t stride = 0;
    std::vector<float> data, peaks;
    std::vector<char> sines;                // verdadeiro ou falso, sem o acesso bit a bit de vector<bool>
    std::vector<std::string> names;
};

} // namespace es3
