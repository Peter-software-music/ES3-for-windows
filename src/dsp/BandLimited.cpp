#include "BandLimited.h"

namespace es3
{
namespace
{
// Degrau e rampa residuais de um sinc janelado de oito pontos (a correcao "limpa").
struct CleanTables
{
    static constexpr int kSize = BlepKernel::kReach * BlepKernel::kDivisions + 2;
    float step[kSize] {}, ramp[kSize] {};

    CleanTables()
    {
        // nucleo h(u), simetrico; corte um pouco abaixo de Nyquist para caber a transicao da janela
        const int n = BlepKernel::kReach * BlepKernel::kDivisions;
        const double cutoff = 0.86, du = 1.0 / BlepKernel::kDivisions;
        auto kernel = [&] (double u)
        {
            const double x = kPi * cutoff * u;
            const double sinc = u < 1e-9 ? 1.0 : std::sin (x) / x;
            const double w = u / BlepKernel::kReach;   // janela de Blackman (metade direita)
            return w >= 1.0 ? 0.0 : sinc * (0.42 + 0.5 * std::cos (kPi * w) + 0.08 * std::cos (2.0 * kPi * w));
        };
        // integra de fora para dentro com a regra do trapezio
        double area = 0.0;
        for (int i = n - 1; i >= 0; --i) { area += 0.5 * (kernel (i * du) + kernel ((i + 1) * du)) * du; step[i] = (float) area; }
        for (int i = 0; i <= n; ++i) step[i] = (float) (step[i] * 0.5 / area);
        double sum = 0.0;
        for (int i = n - 1; i >= 0; --i) { sum += 0.5 * (step[i] + step[i + 1]) * du; ramp[i] = (float) sum; }
    }
};
} // namespace

void BlepKernel::setAliasing (float a)
{
    a = clamp01 (a);
    if (std::fabs (a - current) < 1.0e-6f) return;
    current = a;

    static const CleanTables clean;
    const float g8 = clamp01 (1.0f - 2.0f * a);
    gain2 = a <= 0.5f ? 2.0f * a : 2.0f * (1.0f - a);
    simple = g8 <= 0.0f;

    for (int i = 0; i < kSize; ++i)
    {
        const float v = std::max (0.0f, 1.0f - (float) i / (float) kDivisions);
        stepTable[i] = g8 * clean.step[i] + gain2 * 0.5f * v * v;
        rampTable[i] = g8 * clean.ramp[i] + gain2 * v * v * v * (1.0f / 6.0f);
    }
}

} // namespace es3
