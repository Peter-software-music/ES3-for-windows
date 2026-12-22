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

    float sample (int wave, int mip, double phase) const
    {
        const auto& m = mips[(size_t) mip];
        const double x = phase * (double) m.size;
        const int i = (int) x;
        const float f = (float) (x - (double) i);
        const float* t = data.data() + (size_t) wave * stride + m.offset;
        return t[i] + (t[i + 1] - t[i]) * f;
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
