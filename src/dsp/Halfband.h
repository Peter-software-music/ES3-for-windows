// Troca de taxa por 2 usada pelo modo HQ: filtros de meia banda em dois ramos passa-tudo (Valenzuela e
// Constantinides). Atrasam so umas quatro amostras, sem latencia a compensar no programa hospedeiro.
//   subida:  8 coeficientes, imagens abaixo de -91 dB a partir de 0,56 da taxa normal;
//   descida: 12 coeficientes, dobras abaixo de -123 dB a partir de 0,54 da taxa normal.
#pragma once

#include <array>

#include "MathUtils.h"

namespace es3
{

template <int stages>
struct AllpassPair
{
    std::array<float, (size_t) stages * 2> x {}, y {};       // indices pares: ramo 0; impares: ramo 1

    void clear() { x.fill (0.0f); y.fill (0.0f); }

    void run (const std::array<float, (size_t) stages * 2>& c, float& a, float& b)
    {
        for (size_t i = 0; i < (size_t) stages * 2; i += 2)
        {
            const float ya = c[i] * (a - y[i]) + x[i], yb = c[i + 1] * (b - y[i + 1]) + x[i + 1];
            x[i] = a; x[i + 1] = b;
            y[i] = a = ya; y[i + 1] = b = yb;
        }
    }
};

class HalfbandUp
{
public:
    static constexpr double kDelay = 1.6791;       // atraso dos graves, em amostras da taxa normal

    void clear() { pair.clear(); }
    void settle (float level) { pair.x.fill (level); pair.y.fill (level); }      // como se a entrada ja estivesse parada ali
    void process (const float* in, float* out, int n)             // out recebe 2n amostras
    {
        static constexpr std::array<float, 8> c { 0.047289853111f, 0.172780611039f, 0.338517958454f, 0.506977679191f,
                                                  0.655273068768f, 0.776489919192f, 0.874512613158f, 0.958945718430f };
        for (int i = 0; i < n; ++i)
        {
            float a = in[i], b = in[i];
            pair.run (c, a, b);
            out[2 * i] = a;
            out[2 * i + 1] = b;
        }
    }

private:
    AllpassPair<4> pair;
};

class HalfbandDown
{
public:
    void clear() { pair.clear(); }
    void process (const float* in, float* out, int n)             // in tem 2n amostras
    {
        static constexpr std::array<float, 12> c { 0.027155856726f, 0.103002385560f, 0.213030045920f, 0.339336268910f, 0.466027520120f, 0.582247013857f,
                                                   0.682590764852f, 0.765955282387f, 0.833969241025f, 0.889692653688f, 0.936803111166f, 0.979238729734f };
        for (int i = 0; i < n; ++i)
        {
            float a = in[2 * i + 1], b = in[2 * i];
            pair.run (c, a, b);
            out[i] = 0.5f * (a + b);
        }
    }

private:
    AllpassPair<6> pair;
};

} // namespace es3
