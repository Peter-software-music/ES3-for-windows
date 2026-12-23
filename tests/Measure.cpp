// Mede o motor e imprime linhas "MEDIDA nome = valor", usadas nos documentos e no relatorio do GitHub.
#include <chrono>
#include <cstdio>

#include "TestTools.h"

using namespace es3;
using namespace es3::test;

namespace
{
template <typename... A> void report (const char* name, const char* format, A... values)
{
    char text[256];
    std::snprintf (text, sizeof text, format, values...);
    std::printf ("MEDIDA %s = %s\n", name, text);
}

double hz (int note) { return 440.0 * std::exp2 ((note - 69) / 12.0); }

double aliasing (int note, float amount, double fs)
{
    auto p = plainPatch();
    p[P::Osc1Wave] = 2;
    p[P::Aliasing] = amount;
    const auto a = playNote (p, note, 1.0, fs);
    return inharmonicDb (a.left, fs, hz (note), (size_t) (0.1 * fs), 32768);
}

// -3 dB do passa-baixas, medido com ruido branco contra o mesmo som sem filtro
double cornerHz (int slope, bool filter1)
{
    auto noise = plainPatch();
    noise[P::Osc1On] = noise[P::Osc2On] = 0;
    noise[P::Osc3Wave] = 1;
    noise[P::point (0, P::PtMixX)] = 1; noise[P::point (0, P::PtMixY)] = 0;
    auto filtered = noise;
    filtered[P::FltOn] = 1;
    filtered[P::FltBlend] = filter1 ? -1.0f : 1.0f;
    filtered[filter1 ? P::Flt1Cut : P::Flt2Cut] = 0.56438562f;          // 1 kHz
    filtered[P::Flt2Slope] = (float) slope;
    auto bands = [] (const Patch& p)
    {
        const auto a = playNote (p, 60, 6.0);
        std::vector<double> sum (4096, 0.0);
        for (size_t at = 4800; at + 8192 < a.size(); at += 4096)
        {
            const auto s = powerSpectrum (a.left, at, 8192);
            for (size_t i = 0; i < 4096; ++i) sum[i] += s[i];
        }
        return sum;
    };
    const auto x = bands (noise), y = bands (filtered);
    auto gain = [&] (double f)
    {
        const int centre = (int) (f * 8192 / 48000), half = std::max (2, centre / 12);
        double a = 0, b = 0;
        for (int i = std::max (2, centre - half); i <= centre + half; ++i) { a += x[(size_t) i]; b += y[(size_t) i]; }
        return 10 * std::log10 (b / a);
    };
    const double reference = gain (150);
    for (double f = 200; f < 8000; f *= 1.01) if (gain (f) < reference - 3.0) return f;
    return 0;
}

// energia abaixo da nota em relacao a ela: um oscilador sem cuidado cria ali graves que o ES2 nao tem
double falseLows (int note, float amount, double fs)
{
    auto p = plainPatch();
    p[P::Osc1Wave] = 2;
    p[P::Aliasing] = amount;
    const size_t n = 65536;
    const auto s = powerSpectrum (playNote (p, note, 1.7, fs).left, 4800, n);
    double below = 0, tone = 0;
    for (size_t i = 1; i < s.size(); ++i)
    {
        const double f = (double) i * fs / (double) n;
        if (std::fabs (f - hz (note)) < 4.0) tone += s[i];
        else if (f > 15.0 && f < hz (note) - 4.0) below += s[i];
    }
    return 10 * std::log10 (below / tone);
}

double load (Patch p, int voices, double fs, Quality quality)
{
    p[P::Voices] = 32;
    p[P::Env3Sus] = 1;
    Session s (p, fs);
    s.engine.setQuality (quality);
    s.engine.reset();
    for (int i = 0; i < voices; ++i) s.engine.noteOn (36 + i * 2, 0.8f);
    s.render (0.2);
    double best = 1e9;                        // o menor de tres trechos sofre menos com outros programas
    for (int i = 0; i < 3; ++i)
    {
        const auto start = std::chrono::steady_clock::now();
        s.render (1.0);
        best = std::min (best, std::chrono::duration<double> (std::chrono::steady_clock::now() - start).count());
    }
    return 100.0 * best;
}

void measureAll()
{
    double worst = 0;
    for (int note = 12; note <= 108; note += 6)
    {
        auto p = plainPatch();
        p[P::Osc1Wave] = 5;
        const auto a = playNote (p, note, 2.0);
        worst = std::max (worst, std::fabs (cents (measureFrequency (a.left, 48000.0, hz (note), 4800, 65536, 1024), hz (note))));
    }
    report ("maior erro de afinacao (notas 12 a 108)", "%.4f cents", worst);

    auto p = plainPatch();
    p[P::Osc1Wave] = 5;
    auto residue = [&p] (float amount)
    {
        p[P::Aliasing] = amount;
        const auto s = powerSpectrum (playNote (p, 69, 1.0).left, 4800, 32768);
        double tone = 0, other = 0;
        for (size_t i = 4; i < s.size(); ++i) { const double f = (double) i * 48000 / 32768; if (std::fabs (f - 440) < 8) tone += s[i]; else if (f < 18000) other += s[i]; }
        return 10 * std::log10 (other / tone);
    };
    report ("tudo o que nao e a nota na senoide, la 440 Hz, ate 18 kHz (Aliasing em 0 / 50 / 100%)", "%.1f / %.1f / %.1f dB", residue (0.0f), residue (0.5f), residue (1.0f));

    for (const double fs : { 44100.0, 48000.0, 96000.0 })
        for (const int note : { 60, 84, 108 })
        {
            char name[96];
            std::snprintf (name, sizeof name, "aliasing da dente de serra, nota %d, %.1f kHz (controle em 0 / 30 / 50 / 100%%)", note, fs / 1000);
            report (name, "%.1f / %.1f / %.1f / %.1f dB", aliasing (note, 0.0f, fs), aliasing (note, 0.3f, fs), aliasing (note, 0.5f, fs), aliasing (note, 1.0f, fs));
        }
    for (const int note : { 48, 60, 84 })
    {
        char name[96];
        std::snprintf (name, sizeof name, "graves falsos abaixo da nota %d, 44,1 kHz (controle em 0 / 50 / 100%%)", note);
        report (name, "%.1f / %.1f / %.1f dB", falseLows (note, 0.0f, 44100), falseLows (note, 0.5f, 44100), falseLows (note, 1.0f, 44100));
    }

    report ("filtro 1 passa-baixas ajustado em 1 kHz, ponto de -3 dB", "%.0f Hz", cornerHz (2, true));
    report ("filtro 2 em 1 kHz, ponto de -3 dB (12 / 18 / 24 dB)", "%.0f / %.0f / %.0f Hz", cornerHz (0, false), cornerHz (1, false), cornerHz (2, false));

    Patch q;                                   // tres osciladores, filtros e envelopes
    q[P::point (0, P::PtMixX)] = 0.667f; q[P::point (0, P::PtMixY)] = 0.5f;
    q[P::Flt2Cut] = 0.6f; q[P::Flt2Res] = 0.3f;
    auto both = [] (const char* name, const Patch& patch, Quality quality) { report (name, "%.1f%% / %.1f%%", load (patch, 8, 44100, quality), load (patch, 32, 44100, quality)); };
    both ("uso de um nucleo a 44,1 kHz em Default (8 / 32 vozes)", q, Quality::Default);
    both ("uso de um nucleo a 44,1 kHz em Draft (8 / 32 vozes)", q, Quality::Draft);
    both ("uso de um nucleo a 44,1 kHz em HQ (8 / 32 vozes)", q, Quality::HQ);
    q[P::Osc1Wave] = 8; q[P::Flt2Fm] = 0.3f; q[P::DistAmount] = 0.4f; q[P::ModFxIntensity] = 0.5f;
    both ("Default com FM, FM do filtro, distorcao e chorus (8 / 32 vozes)", q, Quality::Default);
    both ("HQ com FM, FM do filtro, distorcao e chorus (8 / 32 vozes)", q, Quality::HQ);
}
}

int main()
{
    try { measureAll(); }
    catch (const std::exception& e) { std::fprintf (stderr, "medicao interrompida: %s\n", e.what()); return 1; }
    return 0;
}
