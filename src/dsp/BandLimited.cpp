#include "BandLimited.h"

#include <vector>

namespace es3
{
namespace
{
double sinc (double x) { return std::fabs (x) < 1.0e-9 ? 1.0 : std::sin (kPi * x) / (kPi * x); }

// Funcao de Bessel modificada de ordem zero, para a janela de Kaiser.
double bessel0 (double x)
{
    double sum = 1.0, term = 1.0;
    for (int k = 1; k < 60; ++k) { term *= (x / (2.0 * k)) * (x / (2.0 * k)); sum += term; }
    return sum;
}

// ramp(u) = area sob step de u ate o fim do alcance (regra do trapezio)
template <size_t N> void integrate (const std::vector<double>& step, std::array<float, N>& ramp)
{
    double sum = 0.0;
    for (int i = (int) step.size() - 2; i >= 0; --i)
    {
        sum += 0.5 * (step[(size_t) i] + step[(size_t) i + 1]) / BlepTables::kDivisions;
        ramp[(size_t) i] = (float) sum;
    }
}
} // namespace

const BlepTables& BlepTables::get() { static const BlepTables tables; return tables; }

BlepTables::BlepTables()
{
    // ---- limpa: integral de um sinc com janela de Kaiser. Ate 0,40 da taxa a resposta e plana; as dobras so
    // passam de -100 dB acima de 0,40, ou seja, depois de 17,6 kHz a 44,1 kHz.
    {
        const int n = kCleanReach * kDivisions;
        constexpr double beta = 10.0;
        const double norm = 1.0 / bessel0 (beta);
        auto kernel = [&] (int i)
        {
            const double u = (double) i / kDivisions, w = u / kCleanReach;
            return w >= 1.0 ? 0.0 : sinc (u) * bessel0 (beta * std::sqrt (1.0 - w * w)) * norm;
        };
        std::vector<double> step ((size_t) n + 1, 0.0);
        for (int i = n - 1; i >= 0; --i) step[(size_t) i] = step[(size_t) i + 1] + 0.5 * (kernel (i) + kernel (i + 1)) / kDivisions;
        const double scale = 0.5 / step[0];
        for (auto& s : step) s *= scale;
        for (int i = 0; i <= n; ++i) cleanStep[(size_t) i] = (float) step[(size_t) i];
        integrate (step, cleanRamp);
    }

    // ---- medida: soma corrente de impulsos de banda limitada (sinc de oito pontos com janela de Hann), com a soma dos
    // pesos sempre igual a 1. Reproduz as bordas das ondas geradas pelo ES2 com erro eficaz de 0,0002.
    {
        const int n = kMeasuredReach * kDivisions;
        auto window = [] (double x) { return std::fabs (x) >= kMeasuredReach ? 0.0 : sinc (x) * (0.5 + 0.5 * std::cos (kPi * x / kMeasuredReach)); };
        auto weight = [&] (double x)
        {
            const double fraction = x - std::floor (x);
            double sum = 0.0;
            for (int k = -kMeasuredReach; k <= kMeasuredReach; ++k) sum += window (fraction + k);
            return window (x) / sum;
        };
        std::vector<double> step ((size_t) n + 1, 0.0);
        for (int i = 0; i <= n; ++i)
        {
            const double before = -(double) i / kDivisions;          // instante anterior a borda
            for (int k = 0; k < 2 * kMeasuredReach; ++k) step[(size_t) i] += weight (before - k - 0.5);
        }
        for (int i = 0; i <= n; ++i) measuredStep[(size_t) i] = (float) step[(size_t) i];
        integrate (step, measuredRamp);
    }
}

void BlepKernel::setAliasing (float a)
{
    constexpr float measuredAt = 0.30f, standardAt = 0.50f, noneAt = 0.65f, standardGain = 0.4f;
    a = clamp01 (a);
    if (a <= measuredAt)
    {
        gMeasured = a / measuredAt;
        gClean = 1.0f - gMeasured;
        gSimple = 0.0f;
    }
    else if (a < standardAt)
    {
        const float t = (a - measuredAt) / (standardAt - measuredAt);
        gClean = 0.0f;
        gMeasured = 1.0f - t;
        gSimple = standardGain * t;
    }
    else
    {
        gClean = gMeasured = 0.0f;
        gSimple = standardGain * (noneAt - a) / (noneAt - standardAt);
    }
    gBase = std::max (0.0f, 1.0f - (gClean + gMeasured));
    gMissing = gBase - gSimple;
    if (std::fabs (gMissing) < 1.0e-6f) gMissing = 0.0f;

    // senoide: some em 0% e cresce junto com as dobras das outras ondas, sempre uns 10 dB abaixo delas
    gDigital = a <= measuredAt ? lerp (0.0f, 0.06f, a / measuredAt)
             : a <= standardAt ? lerp (0.06f, 0.45f, (a - measuredAt) / (standardAt - measuredAt))
             : a <= noneAt     ? lerp (0.45f, 0.80f, (a - standardAt) / (noneAt - standardAt))
                               : lerp (0.80f, 1.80f, (a - noneAt) / (1.0f - noneAt));
}

} // namespace es3
