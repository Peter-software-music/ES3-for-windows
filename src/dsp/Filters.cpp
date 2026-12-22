#include "Filters.h"

namespace es3
{

// g = tan(pi * fc / fs), com o corte limitado a 47% da taxa de amostragem
static float warp (float cutNorm, float invRate)
{
    const float hz = 20.0f * fastExp2 (10.0f * std::min (std::max (cutNorm, -0.2f), 1.1f));
    return fastTan (kPiF * std::min (hz * invRate, 0.47f));
}

FilterSection::Values FilterSection::convert (const FilterTargets& t, float invRate)
{
    Values v;
    v.g1 = warp (t.cut1, invRate);
    v.k1 = Filter1::damping (t.res1);
    v.g2 = warp (t.cut2, invRate);
    v.k2 = Filter2::feedback (t.res2);
    v.blend = t.blend;
    v.drive = Overdrive::gain (t.drive);
    v.cut2 = t.cut2;
    v.fm = t.fm;
    return v;
}

void FilterSection::snapTo (const FilterTargets& t, float sampleRate)
{
    mode = t;
    invRate = 1.0f / sampleRate;
    cur = goal = convert (t, invRate);
    delta = Values { 0, 0, 0, 0, 0, 0, 0, 0 };
    fmActive = t.fm > 1.0e-4f;
}

void FilterSection::setTargets (const FilterTargets& t, int length, float sampleRate)
{
    mode = t;
    invRate = 1.0f / sampleRate;
    cur = goal;
    goal = convert (t, invRate);
    const float r = 1.0f / (float) length;
    delta = { (goal.g1 - cur.g1) * r, (goal.k1 - cur.k1) * r, (goal.g2 - cur.g2) * r, (goal.k2 - cur.k2) * r,
              (goal.blend - cur.blend) * r, (goal.drive - cur.drive) * r, (goal.cut2 - cur.cut2) * r, (goal.fm - cur.fm) * r };
    fmActive = goal.fm > 1.0e-4f || cur.fm > 1.0e-4f;
}

void FilterSection::process (int n, float* x, const float* sine1)
{
    if (! mode.on) return;

    auto& c = cur;
    auto overdrive = [&c] (float v) { return Overdrive::saturate (c.drive * v) * Overdrive::level (c.drive); };

    for (int i = 0; i < n; ++i)
    {
        c.g1 += delta.g1; c.k1 += delta.k1; c.g2 += delta.g2; c.k2 += delta.k2;
        c.blend += delta.blend; c.drive += delta.drive;
        float g2 = c.g2;
        if (fmActive)
        {
            // a senoide pura do oscilador 1 desloca o corte do filtro 2 em ate +-5 oitavas
            c.cut2 += delta.cut2; c.fm += delta.fm;
            g2 = warp (c.cut2 + 0.5f * c.fm * sine1[i], invRate);
        }
        const float in2 = mode.fat ? 1.0f + c.k2 : 1.0f + Filter2::kMinFeedback;   // "Fat" devolve os graves perdidos
        const float in = x[i], blend = c.blend;

        if (mode.series)
        {
            if (blend >= 0.0f)
            {
                // um overdrive entre os filtros; valores positivos contornam o filtro 1
                const float a = f1.process (in, c.g1, c.k1, mode.mode1);
                x[i] = f2.process (overdrive (a + blend * (in - a)), g2, c.k2, in2, mode.slope2);
            }
            else
            {
                // valores negativos acrescentam um overdrive antes do filtro 1 e contornam o filtro 2
                const float b = -blend;
                const float a = f1.process (in + b * (overdrive (in) - in), c.g1, c.k1, mode.mode1);
                const float d2 = f2.process (overdrive (a), g2, c.k2, in2, mode.slope2);
                x[i] = d2 + b * (a - d2);
            }
        }
        else
        {
            const float d = overdrive (in);
            const float a = f1.process (d, c.g1, c.k1, mode.mode1);
            const float d2 = f2.process (d, g2, c.k2, in2, mode.slope2);
            // -1 = so filtro 1, +1 = so filtro 2; no meio, os dois com ganho 1 (e o que iguala o volume dos presets reais)
            x[i] = a * std::min (1.0f - blend, 1.0f) + d2 * std::min (1.0f + blend, 1.0f);
        }
    }
}

} // namespace es3
