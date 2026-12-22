// Oscilador de baixa frequencia. O LFO 1 existe por voz (reinicia a cada nota); o LFO 2 e unico e corre livre.
#pragma once

#include "Oscillators.h"

namespace es3
{

class Lfo
{
public:
    void seed (std::uint32_t s) { rng = Random (s); }
    void restart()
    {
        phase = 0.0;
        previous = 0.0f;
        next = rng.bi();
        held = next;
        next = rng.bi();
    }

    void advance (double cycles)
    {
        phase += cycles;
        while (phase >= 1.0)
        {
            phase -= 1.0;
            previous = held;
            held = next;
            next = rng.bi();
        }
    }

    // asym: desloca a largura do pulso, transforma triangulo em dente de serra e o zero do dente de serra.
    // curve: suaviza as ondas quadradas e aleatorias; curva o triangulo e os dentes de serra.
    float value (LfoWave wave, float asym = 0.0f, float curve = 0.0f) const
    {
        const float p = (float) phase;
        asym = std::min (std::max (asym, -1.0f), 1.0f);
        curve = std::min (std::max (curve, -1.0f), 1.0f);
        switch (wave)
        {
            case LfoWave::Triangle:
            {
                // comeca em zero e sobe; com asym = +-1 vira dente de serra
                const float peak = 0.25f * (1.0f + 0.996f * asym);          // posicao do maximo: 0 .. 0,5
                const float fall = 1.0f - 2.0f * peak;                      // duracao da descida
                float v;
                if (p < peak) v = p / peak;
                else if (p < peak + fall) v = 1.0f - 2.0f * (p - peak) / fall;
                else v = (p - 1.0f) / peak;
                return bend (v, curve);
            }
            case LfoWave::SawDown: return bend (saw (p, asym), curve);
            case LfoWave::SawUp:   return bend (-saw (p, asym), curve);
            case LfoWave::SquareUni:
            case LfoWave::SquareBi:
            {
                const float w = 0.5f + 0.49f * asym;
                float v = p < w ? 1.0f : -1.0f;
                const float smooth = std::fabs (curve) * 0.5f;
                if (smooth > 0.001f)
                {
                    const float edge = smooth * std::min (w, 1.0f - w);
                    if (p < edge)          v = ease (0.5f + 0.5f * p / edge);
                    else if (p > 1 - edge) v = ease (0.5f * (p - (1 - edge)) / edge);
                    else if (std::fabs (p - w) < edge) v = -ease (0.5f + 0.5f * (p - w) / edge);
                }
                return wave == LfoWave::SquareUni ? 0.5f + 0.5f * v : v;
            }
            case LfoWave::RandomStep:
            {
                const float smooth = std::fabs (curve);
                if (smooth > 0.001f && p < smooth) return lerp (previous, held, 0.5f + 0.5f * ease (p / smooth));
                return held;
            }
            case LfoWave::RandomSmooth: default:
                return lerp (held, next, 0.5f + 0.5f * ease (p));
        }
    }

private:
    static float saw (float p, float asym)
    {
        // asym desloca o ponto em que a rampa cruza o zero
        const float v = 1.0f - 2.0f * p, z = 0.95f * asym;
        return v > z ? (v - z) / (1.0f - z) : (v - z) / (1.0f + z);
    }
    static float ease (float t) { return -std::cos (kPiF * clamp01 (t)); }        // -1 .. +1
    static float bend (float v, float c)
    {
        if (std::fabs (c) < 0.001f) return v;
        const float a = std::fabs (v), e = fastExp2 (-2.0f * c);
        const float r = a <= 0.0f ? 0.0f : std::pow (a, e);
        return v < 0.0f ? -r : r;
    }

    double phase = 0.0;
    float held = 0.0f, previous = 0.0f, next = 0.0f;
    Random rng;
};

} // namespace es3
