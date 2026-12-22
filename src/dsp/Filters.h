// Secao de filtros de uma voz: Drive, Filtro 1 (multimodo de 12 dB), Filtro 2 (passa-baixas de 12/18/24 dB)
// e o cruzamento serie/paralelo controlado por "Blend".
#pragma once

#include "Oscillators.h"

namespace es3
{

// Saturacao de um estagio de overdrive. Com drive = 0 resta apenas a curvatura suave observada nas
// gravacoes de referencia (3o harmonico em torno de -38 dB).
struct Overdrive
{
    static float saturate (float x) { return 2.0f * fastTanh (0.5f * x); }
    static float gain (float drive)  { return fastExp2 (drive * 5.3f); }             // ate +32 dB
    static float level (float gain)  { return 1.0f / (1.0f + 0.7f * (1.0f - 1.0f / gain)); }
};

// Filtro 1: variavel de estado com realimentacao de atraso zero (TPT).
class Filter1
{
public:
    void reset (float kick = 0.0f) { s1 = kick; s2 = 0.0f; }

    // resonance 0..1 -> amortecimento. Em 0 o Q e ~0,65 (medido nas gravacoes); em 1 ha auto-oscilacao.
    static float damping (float resonance)
    {
        const float q = 1.0f - resonance;
        return 1.54f * q * q * (0.35f + 0.65f * q) + 0.10f * q - 0.03f * resonance - 0.10f * q * q * q;
    }

    float process (float x, float g, float k, Filter1Mode mode)
    {
        const float kEff = k + 0.09f * s1 * s1;               // limita a auto-oscilacao, como um circuito
        const float a1 = 1.0f / (1.0f + g * (g + kEff));
        const float v3 = x - s2;
        const float bp = a1 * (s1 + g * v3);
        const float lp = s2 + g * bp;
        s1 = 2.0f * bp - s1;
        s2 = 2.0f * lp - s2;
        switch (mode)
        {
            case Filter1Mode::Lo: return lp;
            case Filter1Mode::Hi: return x - kEff * bp - lp;
            case Filter1Mode::BR: return x - kEff * bp;
            case Filter1Mode::BP: return bp * (0.54f + 0.65f * std::max (kEff, 0.0f));      // ganho 1 na ressonancia minima
            case Filter1Mode::Peak: default: return x + 3.0f * std::max (kEff, 0.0f) * bp;   // +12 dB na frequencia central
        }
    }

private:
    float s1 = 0.0f, s2 = 0.0f;
};

// Filtro 2: escada de quatro polos com realimentacao de atraso zero e saturacao na entrada.
class Filter2
{
public:
    void reset (float kick = 0.0f) { s[0] = kick; s[1] = s[2] = s[3] = 0.0f; }

    // A escada oscila sozinha a partir de 4. No ES2 isso ja acontece com ressonancia 0,77 (ha um preset, "Random Sines",
    // cujo unico som e essa oscilacao); com o maximo em 5,3 o limiar fica em 0,74.
    static constexpr float kMinFeedback = 0.3f, kMaxFeedback = 5.3f;
    static float feedback (float resonance) { return kMinFeedback + resonance * (kMaxFeedback - kMinFeedback); }

    // slope: 0 = 12 dB, 1 = 18 dB, 2 = 24 dB
    float process (float x, float g, float k, float inputGain, int slope)
    {
        const float d = 1.0f / (1.0f + g), G = g * d, G2 = G * G;
        const float past = ((s[0] * G + s[1]) * G2 + s[2] * G + s[3]) * d;      // contribuicao dos estados
        const float y4 = (G2 * G2 * x * inputGain + past) / (1.0f + k * G2 * G2);
        float u = Overdrive::saturate (x * inputGain - k * y4);
        float y[4];
        for (int i = 0; i < 4; ++i)
        {
            const float v = (u - s[i]) * G;
            y[i] = v + s[i];
            s[i] = y[i] + v;
            u = y[i];
        }
        return y[slope + 1];
    }

private:
    float s[4] {};
};

struct FilterTargets
{
    bool on = true, series = true, fat = true;
    Filter1Mode mode1 = Filter1Mode::Lo;
    int slope2 = 2;
    float blend = 0.0f, drive = 0.0f;
    float cut1 = 1.0f, res1 = 0.0f, cut2 = 1.0f, res2 = 0.0f, fm = 0.0f;    // cortes em 0..1 (10 oitavas)
};

class FilterSection
{
public:
    void reset (float kick = 0.0f) { f1.reset (kick); f2.reset (kick); }
    void snapTo (const FilterTargets&, float sampleRate);

    // Valores a atingir ao fim das proximas "length" amostras.
    void setTargets (const FilterTargets&, int length, float sampleRate);

    // x: entrada e saida; sine1: senoide do oscilador 1, que modula o corte do filtro 2.
    void process (int n, float* x, const float* sine1);

private:
    struct Values { float g1 = 0, k1 = 0, g2 = 0, k2 = 0, blend = 0, drive = 1, cut2 = 0, fm = 0; };
    static Values convert (const FilterTargets&, float invRate);

    Filter1 f1;
    Filter2 f2;
    FilterTargets mode;                 // chaves e modos (mudam sem rampa)
    Values cur, goal, delta;
    float invRate = 1.0f / 44100.0f;
    bool fmActive = false;
};

} // namespace es3
