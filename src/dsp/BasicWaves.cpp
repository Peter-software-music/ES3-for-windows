#include "BasicWaves.h"

namespace es3
{
namespace
{
constexpr int H = BasicWaves::kMaxHarmonics, N = BasicWaves::kTableSize;

struct Partial { double c = 0.0, s = 0.0; double energy() const { return c * c + s * s; } };
using Spectrum = std::array<Partial, (size_t) H + 1>;

// As ondas do ES3, nas mesmas fases do oscilador (veja Oscillators.h).
Spectrum idealFor (BasicWave w)
{
    Spectrum x;
    for (int k = 1; k <= H; ++k)
    {
        auto& p = x[(size_t) k];
        const double odd = (k & 1) != 0 ? 1.0 : 0.0;
        switch (w)
        {
            case BasicWave::Sine:     p.s = k == 1 ? 1.0 : 0.0; break;
            case BasicWave::Triangle: p.s = odd * 8.0 / (kPi * kPi * k * k) * (((k - 1) / 2) % 2 == 0 ? 1.0 : -1.0); break;
            case BasicWave::Saw:      p.s = 2.0 / (kPi * k); break;
            case BasicWave::Square:   p.s = odd * 4.0 / (kPi * k); break;
            case BasicWave::Pulse:
            default:
            {
                const double turn = 2.0 * kPi * k / 3.0;
                p.c = 2.0 / (kPi * k) * std::sin (turn);
                p.s = 2.0 / (kPi * k) * (1.0 - std::cos (turn));
                break;
            }
        }
    }
    return x;
}

double energyBetween (const Spectrum& x, int from, int to)
{
    double e = 0.0;
    for (int k = std::max (from, 1); k <= to; ++k) e += x[(size_t) k].energy();
    return e;
}

// Harmonicos da onda importada, no volume e na fase da onda que ela substitui.
Spectrum fitted (const DigiwaveSource& source, const Spectrum& ideal)
{
    const int last = std::min (std::max (source.harmonics, 1), kDigiHarmonics);
    Spectrum x;
    for (int k = 1; k <= last; ++k) x[(size_t) k] = { source.c[(size_t) k], source.s[(size_t) k] };
    const double total = energyBetween (x, 1, last);
    if (total <= 0.0) return ideal;

    // mesma fase no fundamental: Osc Start continua valendo e as ondas continuam se somando
    double turn = 0.0;
    if (x[1].energy() > 1.0e-4 * total) turn = std::atan2 (ideal[1].c, ideal[1].s) - std::atan2 (x[1].c, x[1].s);
    const double scale = std::sqrt (energyBetween (ideal, 1, last) / total);
    for (int k = 1; k <= last; ++k)
    {
        const auto p = x[(size_t) k];
        const double a = std::cos (k * turn) * scale, b = std::sin (k * turn) * scale;
        x[(size_t) k] = { p.c * a + p.s * b, p.s * a - p.c * b };
    }

    // Um ciclo curto nao traz os harmonicos mais agudos, que fariam falta nas notas graves. Eles seguem a lei da onda do
    // ES3 no volume que o fim do arquivo mostra: uma serra continua brilhante, e uma onda sem agudos continua sem eles.
    const double expected = energyBetween (ideal, last / 2 + 1, last);
    double follow = expected > 0.0 ? std::sqrt (energyBetween (x, last / 2 + 1, last) / expected) : 0.0;
    if (follow > 0.7) follow = 1.0;
    for (int k = last + 1; k <= H; ++k) x[(size_t) k] = { ideal[(size_t) k].c * follow, ideal[(size_t) k].s * follow };
    return x;
}
} // namespace

const BasicWaves::Layout& BasicWaves::layout()
{
    static const auto all = []
    {
        Layout m;
        size_t offset = 0;
        for (int i = 0; i < kNumMips; ++i)
        {
            m[(size_t) i].harmonics = std::max (1, (int) std::floor (kMaxHarmonics * std::pow (2.0, -0.5 * i) + 1e-9));
            m[(size_t) i].size = std::max (64, kTableSize >> (i / 2));
            m[(size_t) i].offset = offset;
            offset += (size_t) m[(size_t) i].size + 3;
        }
        return m;
    }();
    return all;
}

int BasicWaves::mipFor (double cyclesPerSample, float limit)
{
    const auto& m = layout();
    const double allowed = cyclesPerSample > 1e-9 ? limit / cyclesPerSample : 1e9;
    int i = 0;
    while (i < kNumMips - 1 && m[(size_t) i].harmonics > allowed) ++i;
    return i;
}

BasicWaves::BasicWaves (const Sources& sources)
{
    std::vector<double> sine ((size_t) N), x ((size_t) N);
    for (int i = 0; i < N; ++i) sine[(size_t) i] = std::sin (2.0 * kPi * i / N);
    const auto& mips = layout();

    for (int w = 0; w < kNumBasicWaves; ++w)
    {
        const auto& source = sources[(size_t) w];
        if (source.name.empty()) continue;
        const auto ideal = idealFor ((BasicWave) w), own = fitted (source, ideal);
        auto& table = tables[(size_t) w];
        table.assign (mips.back().offset + (size_t) mips.back().size + 3, 0.0f);

        // dos graves para os agudos: cada tabela aproveita os harmonicos ja somados para a anterior
        std::fill (x.begin(), x.end(), 0.0);
        int done = 0;
        for (int mi = kNumMips; --mi >= 0;)
        {
            const auto& m = mips[(size_t) mi];
            for (int k = done + 1; k <= m.harmonics; ++k)
            {
                const double c = own[(size_t) k].c - ideal[(size_t) k].c, s = own[(size_t) k].s - ideal[(size_t) k].s;
                if (std::fabs (c) + std::fabs (s) < 1.0e-9) continue;
                for (int i = 0, at = 0; i < N; ++i, at = (at + k) & (N - 1))
                    x[(size_t) i] += c * sine[(size_t) ((at + N / 4) & (N - 1))] + s * sine[(size_t) at];
            }
            done = std::max (done, m.harmonics);
            const int jump = N / m.size;
            for (int i = 0; i < m.size + 3; ++i) table[m.offset + (size_t) i] = (float) x[(size_t) (((i - 1 + m.size) % m.size) * jump)];
        }
    }
}

} // namespace es3
