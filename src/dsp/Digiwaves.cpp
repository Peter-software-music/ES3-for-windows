#include "Digiwaves.h"

#include <functional>

namespace es3
{
namespace
{
constexpr int N = DigiwaveBank::kTableSize, H = DigiwaveBank::kMaxHarmonics;

using Spectrum = DigiwaveSource;

const std::array<double, N>& sineTable()
{
    static const auto t = [] { std::array<double, N> x {}; for (int i = 0; i < N; ++i) x[(size_t) i] = std::sin (2.0 * kPi * i / N); return x; }();
    return t;
}

// amplitude por harmonico, todos em fase de seno
Spectrum fromHarmonics (const std::function<double (int)>& amplitude)
{
    Spectrum sp;
    for (int k = 1; k <= H; ++k) sp.s[(size_t) k] = amplitude (k);
    return sp;
}

// amplitude por harmonico, com fases pseudoaleatorias fixas (menor pico, som mais "digital")
Spectrum withPhases (const std::function<double (int)>& amplitude, unsigned seed)
{
    Spectrum sp;
    Random rng (seed * 7919u + 13u);
    for (int k = 1; k <= H; ++k)
    {
        const double a = amplitude (k), ph = 2.0 * kPi * rng.uni();
        sp.c[(size_t) k] = a * std::sin (ph);
        sp.s[(size_t) k] = a * std::cos (ph);
    }
    return sp;
}

// analisa um ciclo definido no tempo
Spectrum fromWave (const std::function<double (double)>& f)
{
    const auto& sn = sineTable();
    std::array<double, N> x {};
    for (int i = 0; i < N; ++i)   // quatro subamostras por ponto, para suavizar degraus
        for (int j = 0; j < 4; ++j) x[(size_t) i] += 0.25 * f ((i + j * 0.25 - 0.375 + N) / N - std::floor ((i + j * 0.25 - 0.375 + N) / N));
    Spectrum sp;
    for (int k = 1; k <= H; ++k)
    {
        double a = 0, b = 0;
        for (int i = 0; i < N; ++i)
        {
            const int idx = (i * k) & (N - 1);
            a += x[(size_t) i] * sn[(size_t) ((idx + N / 4) & (N - 1))];
            b += x[(size_t) i] * sn[(size_t) idx];
        }
        sp.c[(size_t) k] = a * 2.0 / N;
        sp.s[(size_t) k] = b * 2.0 / N;
    }
    return sp;
}

double gauss (double x, double centre, double width) { const double d = (x - centre) / width; return std::exp (-0.5 * d * d); }

std::vector<DigiwaveSource> buildSpectra()
{
    std::vector<DigiwaveSource> w;
    auto add = [&] (const std::string& family, int number, Spectrum s) { s.name = family + (number > 0 ? std::to_string (number) : ""); w.push_back (std::move (s)); };

    // 1: senoide pura
    add ("sine", 0, fromHarmonics ([] (int k) { return k == 1 ? 1.0 : 0.0; }));

    // 2-9: senoide com um harmonico acrescentado
    const int extra[8] = { 2, 3, 4, 5, 6, 7, 8, 12 };
    for (int i = 0; i < 8; ++i)
        add ("harm", i + 1, fromHarmonics ([&, i] (int k) { return k == 1 ? 1.0 : (k == extra[i] ? 0.6 : 0.0); }));

    // 10-17: registros de orgao (16', 5 1/3', 8', 4', 2 2/3', 2', 1 3/5', 1 1/3', 1')
    const int drawbarHarmonic[9] = { 1, 3, 2, 4, 6, 8, 10, 12, 16 };
    const int registrations[8][9] = { { 0,0,8,0,0,0,0,0,0 }, { 0,0,8,8,0,0,0,0,0 }, { 0,0,8,8,8,0,0,0,0 }, { 8,8,8,0,0,0,0,0,0 },
                                      { 8,0,8,0,8,0,0,0,8 }, { 8,8,8,8,0,0,0,0,0 }, { 8,0,0,0,0,8,8,8,8 }, { 8,8,8,8,8,8,8,8,8 } };
    for (int i = 0; i < 8; ++i)
        add ("orgn", i + 1, fromHarmonics ([&, i] (int k)
        {
            double a = 0;
            for (int d = 0; d < 9; ++d) if (drawbarHarmonic[d] == k) a += registrations[i][d] / 8.0;
            return a;
        }));

    // 18-25: dentes de serra cada vez mais filtrados e ressonantes
    for (int i = 0; i < 8; ++i)
        add ("saw", i + 1, fromHarmonics ([i] (int k)
        {
            if (i < 4) return std::pow ((double) k, -(1.0 + 0.35 * i));
            const double fc = 6.0 * (i - 3), r = k / fc;                       // passa-baixas ressonante de 12 dB
            return (1.0 / k) / std::sqrt ((1 - r * r) * (1 - r * r) + 0.04 * r * r);
        }));

    // 26-31: variacoes so com harmonicos impares
    for (int i = 0; i < 6; ++i)
        add ("sqr", i + 1, fromHarmonics ([i] (int k)
        {
            if ((k & 1) == 0) return 0.0;
            const double base = std::pow ((double) k, -(0.7 + 0.25 * i));
            return i == 5 && ((k / 2) & 1) ? -base : base;
        }));

    // 32-37: pulsos
    const double widths[6] = { 1.0 / 3, 0.25, 0.2, 0.125, 0.0833, 0.05 };
    for (int i = 0; i < 6; ++i)
        add ("puls", i + 1, fromWave ([&, i] (double p) { return p < widths[i] ? 1.0 : -widths[i] / (1 - widths[i]); }));

    // 38-45: espectros de oscilador sincronizado (janela decrescente evita o degrau)
    for (int i = 0; i < 8; ++i)
        add ("sync", i + 1, fromWave ([i] (double p)
        {
            const double ratio = 1.5 + 0.75 * i, q = p * ratio;
            return (1.0 - 2.0 * (q - std::floor (q))) * (1.0 - p);
        }));

    // 46-55: vogais (dois formantes aproximados, em harmonicos de uma nota proxima de 110 Hz)
    const double formants[5][3] = { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 }, { 570, 840, 2410 }, { 300, 870, 2240 } };
    for (int i = 0; i < 10; ++i)
        add ("vox", i + 1, fromHarmonics ([&, i] (int k)
        {
            const double f = k * (i < 5 ? 110.0 : 220.0);
            const double* fm = formants[i % 5];
            return std::pow ((double) k, -0.8) * (0.03 + gauss (f, fm[0], 110) + 0.6 * gauss (f, fm[1], 130) + 0.35 * gauss (f, fm[2], 170));
        }));

    // 56-63: vidros e sinos (parciais esparsos)
    const int glass[8][5] = { { 1, 4, 11, 0, 0 }, { 1, 6, 13, 0, 0 }, { 1, 5, 9, 17, 0 }, { 2, 7, 15, 0, 0 },
                              { 1, 3, 10, 21, 0 }, { 1, 8, 19, 30, 0 }, { 2, 5, 11, 23, 37 }, { 1, 9, 14, 25, 41 } };
    for (int i = 0; i < 8; ++i)
        add ("glas", i + 1, withPhases ([&, i] (int k)
        {
            for (int j = 0; j < 5; ++j) if (glass[i][j] == k) return std::pow (0.62, j);
            return 0.0;
        }, 100u + (unsigned) i));

    // 64-71: modulacao de frequencia (relacao e indice)
    const double fmRatio[8] = { 1, 2, 3, 1, 4, 5, 7, 3 }, fmIndex[8] = { 1.0, 1.4, 1.2, 3.0, 2.0, 2.5, 1.6, 4.5 };
    for (int i = 0; i < 8; ++i)
        add ("fm", i + 1, fromWave ([&, i] (double p) { return std::sin (2 * kPi * p + fmIndex[i] * std::sin (2 * kPi * fmRatio[i] * p)); }));

    // 72-77: palhetas
    for (int i = 0; i < 6; ++i)
        add ("reed", i + 1, fromHarmonics ([i] (int k)
        {
            const double centre = 3.0 + 2.2 * i;
            return (0.25 + 1.4 * gauss (k, centre, 1.6 + 0.5 * i)) * std::pow ((double) k, -0.75) * ((i & 1) && (k & 1) == 0 ? 0.3 : 1.0);
        }));

    // 78-83: cordas (dente de serra com filtro pente do ponto de excitacao)
    for (int i = 0; i < 6; ++i)
        add ("stng", i + 1, withPhases ([i] (int k)
        {
            const double pick = 1.0 / (3.3 + 1.7 * i);
            return std::fabs (std::sin (kPi * k * pick)) * std::pow ((double) k, -1.05);
        }, 300u + (unsigned) i));

    // 84-92: ondas em degraus, com cara de tabela de poucos bits
    for (int i = 0; i < 9; ++i)
        add ("digi", i + 1, fromWave ([i] (double p)
        {
            const int steps = 4 + 3 * i;
            const double q = std::floor (p * steps) / steps;
            const double a = std::sin (2 * kPi * q), b = std::sin (2 * kPi * (i + 2) * q + i);
            return 0.7 * a + 0.5 * b * (i & 1 ? 1.0 - q : 1.0);
        }));

    // 93-100: aglomerados de harmonicos agudos
    for (int i = 0; i < 8; ++i)
        add ("clus", i + 1, withPhases ([i] (int k)
        {
            const double centre = 6.0 + 4.5 * i;
            return (k == 1 ? 0.8 : 0.0) + gauss (k, centre, 1.2 + 0.35 * i) * (0.4 + 0.6 * ((k * 7 + i) % 3 == 0));
        }, 500u + (unsigned) i));

    return w;
}

} // namespace

const std::vector<DigiwaveSource>& nativeDigiwaves()
{
    static const auto w = buildSpectra();
    return w;
}

const std::array<std::string, (size_t) kNumDigiwaves>& digiwaveNames()
{
    static const auto names = []
    {
        std::array<std::string, (size_t) kNumDigiwaves> n;
        const auto& w = nativeDigiwaves();
        for (size_t i = 0; i < n.size(); ++i) n[i] = w[i].name;
        return n;
    }();
    return names;
}

const std::array<DigiwaveBank::Mip, (size_t) DigiwaveBank::kNumMips>& DigiwaveBank::mipLayout()
{
    static const auto layout = []
    {
        std::array<Mip, (size_t) kNumMips> m;
        size_t offset = 0;
        for (int i = 0; i < kNumMips; ++i)
        {
            m[(size_t) i].harmonics = std::max (1, (int) std::floor (kMaxHarmonics * std::pow (2.0, -0.5 * i) + 1e-9));
            m[(size_t) i].size = std::max (64, kTableSize >> (i / 2));
            m[(size_t) i].offset = offset;
            offset += (size_t) m[(size_t) i].size + 3;       // um ponto antes e dois depois, para a interpolacao
        }
        return m;
    }();
    return layout;
}

int DigiwaveBank::mipFor (double cyclesPerSample, float limit)
{
    const auto& m = mipLayout();
    const double allowed = cyclesPerSample > 1e-9 ? limit / cyclesPerSample : 1e9;
    int i = 0;
    while (i < kNumMips - 1 && m[(size_t) i].harmonics > allowed) ++i;
    return i;
}

const DigiwaveBank& DigiwaveBank::native() { static const DigiwaveBank bank (nativeDigiwaves()); return bank; }

DigiwaveBank::DigiwaveBank (const std::vector<DigiwaveSource>& list) : mips (mipLayout())
{
    const size_t total = std::min (list.size(), (size_t) kNumDigiwaves);
    stride = mips.back().offset + (size_t) mips.back().size + 3;
    data.assign (stride * total, 0.0f);
    peaks.assign (total, 0.0f);
    const auto& sn = sineTable();
    std::array<double, (size_t) kTableSize> x {};

    for (size_t w = 0; w < total; ++w)
    {
        const auto& sp = list[w];
        names.push_back (sp.name);
        double energy = 0.0;
        for (size_t k = 1; k <= (size_t) kMaxHarmonics; ++k) energy += sp.c[k] * sp.c[k] + sp.s[k] * sp.s[k];
        sines.push_back (energy - sp.c[1] * sp.c[1] - sp.s[1] * sp.s[1] < 1.0e-4 * energy);
        double scale = 0.0;
        for (int mi = 0; mi < kNumMips; ++mi)
        {
            const auto& m = mips[(size_t) mi];
            const int jump = kTableSize / m.size;
            std::fill (x.begin(), x.begin() + m.size, 0.0);
            for (int k = 1; k <= m.harmonics; ++k)
            {
                const double c = sp.c[(size_t) k], s = sp.s[(size_t) k];
                if (std::fabs (c) + std::fabs (s) < 1e-7) continue;
                for (int i = 0; i < m.size; ++i)
                {
                    const int idx = (i * jump * k) & (kTableSize - 1);
                    x[(size_t) i] += c * sn[(size_t) ((idx + kTableSize / 4) & (kTableSize - 1))] + s * sn[(size_t) idx];
                }
            }
            if (mi == 0)   // mesmo volume medio para todas; as muito pontudas ficam limitadas pelo pico
            {
                double sum = 0, peak = 0; int at = 0;
                for (int i = 0; i < m.size; ++i)
                {
                    sum += x[(size_t) i] * x[(size_t) i];
                    if (x[(size_t) i] > x[(size_t) at]) at = i;
                    peak = std::max (peak, std::fabs (x[(size_t) i]));
                }
                scale = peak > 0.0 ? std::min (0.88 / std::sqrt (sum / m.size), 2.1 / peak) : 0.0;
                peaks[w] = (float) at / (float) m.size;
            }
            float* t = data.data() + w * stride + m.offset;
            for (int i = 0; i < m.size + 3; ++i) t[i] = (float) (x[(size_t) ((i - 1 + m.size) % m.size)] * scale);
        }
    }
}

} // namespace es3
