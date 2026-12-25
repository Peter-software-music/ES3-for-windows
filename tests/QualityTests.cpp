// Modos de qualidade (Draft, Default e HQ) e protecoes do motor contra trabalho inutil.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <chrono>

#include "TestTools.h"

using namespace es3;
using namespace es3::test;
using Catch::Approx;

namespace
{
constexpr Quality kModes[] = { Quality::Draft, Quality::Default, Quality::HQ };
const char* nameOf (Quality q) { return q == Quality::Draft ? "Draft" : (q == Quality::HQ ? "HQ" : "Default"); }

Audio play (Patch p, Quality q, int note, double seconds, double fs = 48000.0, int block = 256)
{
    Session s (p, fs);
    s.engine.setQuality (q);
    s.engine.reset();
    s.engine.noteOn (note, 1.0f);
    return s.render (seconds, block);
}

// filtros, distorcao, FM e efeitos em uso
Patch busyPatch()
{
    Patch p;
    p[P::Osc1Wave] = 8; p[P::Osc2Wave] = 5; p[P::Osc3Wave] = 1;
    p[P::point (0, P::PtMixX)] = 0.667f; p[P::point (0, P::PtMixY)] = 0.5f;
    p[P::Flt2Cut] = 0.6f; p[P::Flt2Res] = 0.4f; p[P::Flt2Fm] = 0.2f; p[P::FltDrive] = 0.3f;
    p[P::DistAmount] = 0.4f; p[P::ModFxIntensity] = 0.4f; p[P::SineLevel] = 0.3f;
    return p;
}
}

TEST_CASE ("Os tres modos de qualidade tem a mesma afinacao, o mesmo nivel e o mesmo timbre", "[qualidade]")
{
    for (const float wave : { 2.0f, 3.0f, 5.0f })
    {
        auto p = plainPatch();
        p[P::Osc1Wave] = wave;
        p[P::FltOn] = 1; p[P::Flt1Cut] = 1.0f; p[P::Flt2Cut] = 0.62f; p[P::Flt2Res] = 0.2f;      // passa-baixas em ~1,5 kHz
        const double f0 = noteToHz (57);
        const auto reference = play (p, Quality::Default, 57, 1.0);
        for (auto q : kModes)
        {
            const auto a = play (p, q, 57, 1.0);
            INFO (nameOf (q) << ", forma " << wave);
            REQUIRE (cents (measureFrequency (a.left, a.fs, f0, 4800, 32768, 1024), f0) == Approx (0.0).margin (0.02));
            for (int k = 1; k <= 9; k += wave == 3.0f ? 2 : 1)
            {
                if (wave == 5.0f && k > 1) break;
                INFO ("harmonico " << k);
                REQUIRE (toDb (toneAmplitude (a.left, a.fs, k * f0, 4800, 38400) / toneAmplitude (reference.left, a.fs, k * f0, 4800, 38400)) == Approx (0.0).margin (0.35));
            }
        }
    }
}

TEST_CASE ("HQ reduz as dobras criadas pela distorcao, pelo FM e pelo drive", "[qualidade][aliasing]")
{
    auto residue = [] (const Patch& p, Quality q, int note)
    {
        const auto a = play (p, q, note, 1.6);
        return inharmonicDb (a.left, a.fs, noteToHz (note), 4800, 65536);
    };
    auto distortion = plainPatch();
    distortion[P::Osc1Wave] = 5; distortion[P::Aliasing] = 0;
    distortion[P::DistAmount] = 1.0f; distortion[P::DistHard] = 1; distortion[P::DistTone] = 1.0f;
    auto fm = plainPatch();
    fm[P::Osc1Wave] = 9; fm[P::Osc2Wave] = 4;               // a senoide modulada pelo triangulo do oscilador 2
    fm[P::Aliasing] = 0;
    auto drive = plainPatch();
    drive[P::Osc1Wave] = 5; drive[P::Aliasing] = 0; drive[P::FltOn] = 1; drive[P::FltDrive] = 1.0f; drive[P::Flt1Cut] = drive[P::Flt2Cut] = 1.0f;

    struct Case { const char* name; Patch p; int note; double gain; };
    for (const auto& c : { Case { "distorcao", distortion, 100, 8.0 }, Case { "FM", fm, 91, 8.0 }, Case { "drive", drive, 103, 8.0 } })
    {
        const double normal = residue (c.p, Quality::Default, c.note), hq = residue (c.p, Quality::HQ, c.note);
        INFO (c.name << ": Default " << normal << " dB, HQ " << hq << " dB");
        REQUIRE (hq < normal - c.gain);
    }
}

TEST_CASE ("O resultado nao depende do tamanho do bloco em nenhum modo", "[qualidade]")
{
    for (auto q : kModes)
    {
        const auto reference = play (busyPatch(), q, 50, 0.25, 44100, 512);
        REQUIRE (peak (reference.left) > 0.05);
        for (int block : { 1, 5, 31, 100, 1024 })
        {
            INFO (nameOf (q) << ", bloco " << block);
            const auto a = play (busyPatch(), q, 50, 0.25, 44100, block);
            REQUIRE (a.left == reference.left);
            REQUIRE (a.right == reference.right);
        }
    }
}

TEST_CASE ("A nota nao atrasa em HQ", "[qualidade][midi]")
{
    auto p = plainPatch();
    p[P::Osc1Wave] = 2;
    p[P::OscStart] = (float) (int) OscStart::Soft;
    p[P::Aliasing] = 0;
    auto onset = [&] (Quality q)         // amostra em que a serra (descendente a partir de zero) cruza um nivel fixo
    {
        const auto a = play (p, q, 45, 0.05);
        size_t i = 0;
        while (i < a.size() && a.left[i] > -0.05f) ++i;
        return (int) i;
    };
    REQUIRE (std::abs (onset (Quality::HQ) - onset (Quality::Default)) <= 5);         // so o atraso natural dos filtros de meia banda
}

TEST_CASE ("Trocar a qualidade com notas soando nao causa estalo nem falha", "[qualidade]")
{
    auto p = plainPatch();
    p[P::Osc1Wave] = 5;
    p[P::Voices] = 16;
    Session s (p, 48000);
    for (int note : { 45, 52, 57 }) s.engine.noteOn (note, 0.8f);
    double jump = 0, normal = 0;
    float last = 0.0f;
    auto listen = [&] (double seconds, double& worst)
    {
        const auto a = s.render (seconds, 64);
        for (float v : a.left) { REQUIRE (std::isfinite (v)); worst = std::max (worst, (double) std::fabs (v - last)); last = v; }
        return rms (a.left);
    };
    listen (0.3, normal);
    const double level = listen (0.2, normal);
    for (auto q : { Quality::HQ, Quality::Draft, Quality::Default, Quality::Draft, Quality::HQ, Quality::Default })
    {
        s.engine.setQuality (q);
        listen (0.05, jump);
        INFO (nameOf (q));
        REQUIRE (s.engine.activeVoices() == 3);                        // as notas continuam
        REQUIRE (listen (0.2, jump) == Approx (level).epsilon (0.1));
    }
    INFO ("maior passo entre amostras: " << jump << " na troca, " << normal << " sem troca");
    REQUIRE (jump < 4.0 * normal);
}

TEST_CASE ("Quatro vozes filtradas juntas dao o mesmo resultado de uma por vez", "[qualidade][filtros]")
{
    Random rng (7);
    for (bool series : { true, false })
        for (int mode = 0; mode < 5; ++mode)
        {
            FilterSection one[5], group[5];
            std::vector<std::vector<float>> a (5), b (5), sine (5);
            FilterSection* pointers[5];
            float* x[5];
            const float* sn[5];
            for (int v = 0; v < 5; ++v)
            {
                FilterTargets t;
                t.series = series; t.mode1 = (Filter1Mode) mode; t.slope2 = mode % 3; t.fat = v % 2 == 0;
                t.blend = -1.0f + 0.5f * (float) v; t.drive = 0.2f * (float) v;
                t.cut1 = 0.3f + 0.1f * (float) v; t.cut2 = 0.9f - 0.1f * (float) v; t.res1 = 0.2f * (float) v; t.res2 = 0.15f * (float) v;
                t.fm = v == 2 ? 0.4f : 0.0f;
                t.classic = v != 3;
                t.band[0] = (ResonanceBand) ((v + mode) % 4); t.band[1] = (ResonanceBand) ((2 * v + mode) % 4);
                if (v == 0) t.cut2 = 1; else if (v == 1) t.cut1 = 1;                                // com e sem o shelf do corte no maximo
                for (auto* f : { &one[v], &group[v] })
                {
                    f->snapTo (t, 48000.0f);
                    auto next = t;
                    next.cut1 += 0.1f; next.blend *= 0.5f; next.drive += 0.1f;
                    f->setTargets (next, 27, 48000.0f);
                }
                for (int i = 0; i < 27; ++i) { a[(size_t) v].push_back (rng.bi()); sine[(size_t) v].push_back (rng.bi()); }
                b[(size_t) v] = a[(size_t) v];
                pointers[v] = &group[v]; x[v] = b[(size_t) v].data(); sn[v] = sine[(size_t) v].data();
                one[v].process (13, a[(size_t) v].data(), sine[(size_t) v].data());                 // e em dois trechos
                one[v].process (14, a[(size_t) v].data() + 13, sine[(size_t) v].data() + 13);
            }
            FilterSection::process (pointers, 5, 27, x, sn);
            INFO ((series ? "serie" : "paralelo") << ", modo " << mode);
            REQUIRE (a == b);
        }
}

TEST_CASE ("Vozes em silencio nao sobrecarregam o processador", "[qualidade][desempenho]")
{
    // com os osciladores desligados, o estado dos filtros encolhe ate numeros "desnormais", muito lentos
    Patch p;
    p[P::Voices] = 32;
    Session s (p, 44100);
    for (int i = 0; i < 32; ++i) s.engine.noteOn (36 + i, 0.8f);
    auto seconds = [&] { double best = 1e9; for (int i = 0; i < 5; ++i) { const auto t = std::chrono::steady_clock::now(); s.render (0.1); best = std::min (best, std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count()); } return best; };
    s.render (0.2);
    const double sounding = seconds();
    p[P::Osc1On] = p[P::Osc2On] = p[P::Osc3On] = 0;
    s.engine.setPatch (p);
    s.render (1.0);
    const double silent = seconds();
    INFO ("som: " << 1000 * sounding << " ms, silencio: " << 1000 * silent << " ms por 100 ms");
    REQUIRE (silent < 2.0 * sounding + 0.002);
}
