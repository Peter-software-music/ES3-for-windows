// Funcoes matematicas usadas pelo motor. Nenhuma delas aloca memoria ou bloqueia.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

// Funcoes pequenas do caminho do audio. O compilador do Windows precisa da ordem explicita para embutir as que
// trabalham com quatro valores (Simd.h); sem ela, cada soma passa pela memoria.
#ifdef _MSC_VER
 #define ES3_INLINE __forceinline
#else
 #define ES3_INLINE inline
#endif

namespace es3
{

constexpr double kPi = 3.14159265358979323846;
constexpr float  kPiF = 3.14159265358979323846f;

// Tamanho do passo de controle: envelopes, LFOs e modulacoes sao recalculados a cada 16 amostras
// e interpolados linearmente entre um passo e outro. Em Draft o passo e de 32 amostras; em HQ, de 8.
constexpr int kTick = 16, kMaxTick = 32;

// Qualidade do processamento. Os osciladores sao os mesmos nas tres, para o carater do som nao mudar.
//   Draft: passo longo, para ocupar menos o processador;
//   HQ: filtros, saturacao, FM e distorcao no dobro da taxa de amostragem.
enum class Quality { Draft, Default, HQ };

inline float clamp01 (float x) { return std::min (std::max (x, 0.0f), 1.0f); }
inline float lerp (float a, float b, float t) { return a + (b - a) * t; }

// Triangulo de mistura: a parte de cada oscilador, somando 1. Sobre um lado, dois osciladores se cruzam e o terceiro fica
// mudo. Cantos no painel: oscilador 1 em (1, 1), oscilador 2 em (0, 0,5) e oscilador 3 em (1, 0).
inline std::array<float, 3> mixWeights (float x, float y)
{
    const std::array<float, 3> w { std::max (y - 0.5f * (1.0f - x), 0.0f), std::max (1.0f - x, 0.0f), std::max (0.5f + 0.5f * x - y, 0.0f) };
    const float sum = std::max (w[0] + w[1] + w[2], 1.0e-6f);
    return { w[0] / sum, w[1] / sum, w[2] / sum };
}

inline double noteToHz (double note) { return 440.0 * std::exp2 ((note - 69.0) / 12.0); }
inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }

// tanh racional (Pade 3/2) limitado: erro maximo de ~2,4% e saturacao exata em +-1.
inline float fastTanh (float x)
{
    x = std::min (std::max (x, -3.0f), 3.0f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// tan(x) para 0 <= x < pi/2 (Pade 5/4); usada no calculo dos coeficientes dos filtros.
inline float fastTan (float x)
{
    const float x2 = x * x;
    return x * (945.0f + x2 * (-105.0f + x2)) / (945.0f + x2 * (-420.0f + 15.0f * x2));
}

// 2^x com erro relativo < 2e-5 (parte inteira pelo expoente IEEE, fracionaria por polinomio).
inline float fastExp2 (float x)
{
    x = std::min (std::max (x, -126.0f), 126.0f);
    const float fl = std::floor (x);
    const float f = x - fl;
    const float p = 1.0f + f * (0.69314718f + f * (0.24022651f + f * (0.05550411f + f * (0.00961813f + f * 0.00133336f))));
    union { std::uint32_t i; float v; } u;
    u.i = (std::uint32_t) ((int) fl + 127) << 23;
    return u.v * p;
}

// Gerador pseudoaleatorio rapido e deterministico (xorshift32).
class Random
{
public:
    explicit Random (std::uint32_t seed = 0x9E3779B9u) : s (seed ? seed : 1u) {}
    std::uint32_t next()  { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni()           { return (float) (next() >> 8) * (1.0f / 16777216.0f); }        // [0, 1)
    float bi()            { return (float) (std::int32_t) next() * (1.0f / 2147483648.0f); }  // [-1, 1)
private:
    std::uint32_t s;
};

} // namespace es3
