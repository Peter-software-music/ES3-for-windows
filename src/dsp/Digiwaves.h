// "Digiwaves" do ES3: 100 formas de onda digitais de ciclo unico, geradas matematicamente.
// As Digiwaves originais do ES2 sao amostras da Apple e NAO foram copiadas; estas sao proprias do ES3.
#pragma once

#include <array>
#include <string>
#include <vector>

#include "../params/Parameters.h"
#include "MathUtils.h"

namespace es3
{

const std::array<std::string, (size_t) kNumDigiwaves>& digiwaveNames();   // ate 5 letras, como no visor

class DigiwaveBank
{
public:
    static constexpr int kMaxHarmonics = 128;
    static constexpr int kTableSize = 1024;
    static constexpr int kNumMips = 15;     // duas tabelas por oitava

    static const DigiwaveBank& get();       // construida na primeira chamada (nunca no thread de audio)

    // Maior tabela cujo harmonico mais agudo nao passa de "limit" (fracao da taxa de amostragem).
    static int mipFor (double cyclesPerSample, float limit);

    // Leitura com interpolacao cubica (Hermite de quatro pontos).
    float sample (int wave, int mip, double phase) const
    {
        const auto& m = mips[(size_t) mip];
        const double x = phase * (double) m.size;
        const int i = std::min ((int) x, m.size - 1);
        const float f = (float) (x - (double) i);
        const float* t = data.data() + (size_t) wave * stride + m.offset + i;     // t[0] e o ponto anterior
        const float c1 = 0.5f * (t[2] - t[0]);
        const float c2 = t[0] - 2.5f * t[1] + 2.0f * t[2] - 0.5f * t[3];
        const float c3 = 0.5f * (t[3] - t[0]) + 1.5f * (t[1] - t[2]);
        return ((c3 * f + c2) * f + c1) * f + t[1];
    }

    float peakPhase (int wave) const { return peaks[(size_t) wave]; }   // fase do ponto mais alto

private:
    DigiwaveBank();
    struct Mip { size_t offset = 0; int size = 0, harmonics = 0; };
    static const std::array<Mip, (size_t) kNumMips>& mipLayout();
    std::array<Mip, (size_t) kNumMips> mips;
    size_t stride = 0;
    std::vector<float> data;
    std::array<float, (size_t) kNumDigiwaves> peaks {};
};

} // namespace es3
