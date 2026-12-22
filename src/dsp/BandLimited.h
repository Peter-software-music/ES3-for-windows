// Descontinuidades com banda limitada (BLEP) e controle do aliasing historico.
//
// O sintetizador original e de 2001: seus osciladores soam limpos, mas nao perfeitos. As gravacoes de
// referencia mostram, nas ondas dente de serra e quadrada, a queda de agudos caracteristica (sinc^2) de uma
// correcao de dois pontos a 48 kHz e excluem um oscilador sem correcao nenhuma. Por isso o padrao do ES3
// (aliasing = 0,5) e a correcao de dois pontos. O controle avancado permite ir ate uma correcao de oito
// pontos (0 = mais limpo) ou retirar a correcao (1 = aliasing maximo). Nenhum ruido e acrescentado.
#pragma once

#include "MathUtils.h"

namespace es3
{

class BlepKernel
{
public:
    static constexpr int kReach = 4;        // amostras alcancadas de cada lado
    static constexpr int kDivisions = 256;  // subdivisoes por amostra

    void setAliasing (float amount01);      // 0 = limpo, 0,5 = padrao, 1 = sem correcao

    bool twoPoint() const  { return simple; }
    float twoPointGain() const { return gain2; }

    // u = distancia (em amostras) ate a descontinuidade, 0 <= u <= 4
    float stepResidual (float u) const { return look (stepTable, u); }
    float rampResidual (float u) const { return look (rampTable, u); }

private:
    static constexpr int kSize = kReach * kDivisions + 2;
    static float look (const float* t, float u)
    {
        const float x = u * (float) kDivisions;
        const int i = (int) x;
        return t[i] + (t[i + 1] - t[i]) * (x - (float) i);
    }

    float stepTable[kSize] {}, rampTable[kSize] {};
    float gain2 = 1.0f, current = -1.0f;
    bool simple = true;
};

// Fila circular que acumula as amostras e as correcoes. A saida tem atraso fixo de kReach amostras,
// igual para todos os osciladores, preservando as relacoes de fase entre eles.
class BlepRing
{
public:
    void clear() { for (auto& x : b) x = 0.0f; pos = 0; }

    void add (float v) { b[(pos + 4) & 15] += v; }

    // Degrau de altura h na fracao t (0..1) entre a amostra atual e a proxima.
    void step (const BlepKernel& k, float h, float t) { stepFrom (k, h, t, pos + 4); }

    // Degrau exatamente na amostra atual (que ja contem o valor novo).
    void stepNow (const BlepKernel& k, float h) { stepFrom (k, h, 1.0f, pos + 3); }

    // Mudanca de inclinacao (por amostra) na fracao t.
    void ramp (const BlepKernel& k, float ds, float t)
    {
        const int c = pos + 4;
        if (k.twoPoint())
        {
            const float g = ds * k.twoPointGain() * (1.0f / 6.0f), a = 1.0f - t;
            b[c & 15] += g * a * a * a;
            b[(c + 1) & 15] += g * t * t * t;
            return;
        }
        for (int j = 0; j < 4; ++j)
        {
            b[(c - j) & 15]     += ds * k.rampResidual ((float) j + t);
            b[(c + 1 + j) & 15] += ds * k.rampResidual ((float) (j + 1) - t);
        }
    }

    float pop()
    {
        const float v = b[pos];
        b[pos] = 0.0f;
        pos = (pos + 1) & 15;
        return v;
    }

private:
    void stepFrom (const BlepKernel& k, float h, float t, int c)
    {
        if (k.twoPoint())
        {
            const float g = 0.5f * h * k.twoPointGain(), a = 1.0f - t;
            b[c & 15] += g * a * a;
            b[(c + 1) & 15] -= g * t * t;
            return;
        }
        for (int j = 0; j < 4; ++j)
        {
            b[(c - j) & 15]     += h * k.stepResidual ((float) j + t);
            b[(c + 1 + j) & 15] -= h * k.stepResidual ((float) (j + 1) - t);
        }
    }

    float b[16] {};
    int pos = 0;
};

} // namespace es3
