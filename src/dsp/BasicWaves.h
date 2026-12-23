// Ondas basicas (senoide, triangulo, dente de serra, quadrada e pulso) trocadas por ondas importadas pelo usuario.
//
// O oscilador continua gerando a propria onda, com a correcao de bordas, o sync e a largura de pulso de sempre. Aqui fica
// so a diferenca entre a onda importada e a dele, harmonico por harmonico: a soma das duas e a onda importada.
#pragma once

#include "Digiwaves.h"

namespace es3
{

enum class BasicWave { Sine, Triangle, Saw, Square, Pulse, Count };
constexpr int kNumBasicWaves = (int) BasicWave::Count;

class BasicWaves
{
public:
    static constexpr int kMaxHarmonics = 512, kTableSize = 4096, kNumMips = 19;      // duas tabelas por oitava
    using Sources = std::array<DigiwaveSource, (size_t) kNumBasicWaves>;             // sem nome = continua a do ES3

    explicit BasicWaves (const Sources&);           // nunca no thread de audio

    bool has (BasicWave w) const { return ! tables[(size_t) w].empty(); }
    static int mipFor (double cyclesPerSample, float limit);
    float difference (BasicWave w, int mip, double phase) const
    {
        const auto& t = tables[(size_t) w];
        if (t.empty()) return 0.0f;
        const auto& m = layout()[(size_t) mip];
        const double x = phase * (double) m.size;
        const int i = std::min ((int) x, m.size - 1);
        return hermite (t.data() + m.offset + i, (float) (x - (double) i));
    }

private:
    struct Mip { size_t offset = 0; int size = 0, harmonics = 0; };
    using Layout = std::array<Mip, (size_t) kNumMips>;
    static const Layout& layout();
    std::array<std::vector<float>, (size_t) kNumBasicWaves> tables;
};

} // namespace es3
