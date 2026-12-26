// Parte 4: Filtro 1, Filtro 2, Drive e cruzamento entre os filtros.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "TestTools.h"

using namespace es3;
using namespace es3::test;
using Catch::Approx;

namespace
{
constexpr double kFs = 48000.0;
float cutFor (double hz) { return (float) (std::log2 (hz / 20.0) / 10.0); }
float knobFor (double hz) { return knobFromCut (cutFor (hz)); }

// Ganho (dB) da secao de filtros para uma senoide de amplitude dada.
double gainDb (const FilterTargets& t, double hz, double amplitude = 0.01)
{
    FilterSection f;
    f.snapTo (t, (float) kFs);
    std::vector<float> x (24000);
    for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (amplitude * std::sin (2 * kPi * hz * (double) i / kFs));
    std::vector<float> none ((size_t) kTick);
    for (size_t i = 0; i + kTick <= x.size(); i += kTick)
    {
        f.setTargets (t, kTick, (float) kFs);
        f.process (kTick, x.data() + i, none.data());
    }
    return toDb (toneAmplitude (x, kFs, hz, 9600, 14400) / amplitude);
}

FilterTargets onlyF1 (Filter1Mode m, double hz, float res)
{
    FilterTargets t;
    t.series = false; t.blend = -1; t.mode1 = m; t.cut1 = cutFor (hz); t.res1 = res;
    return t;
}

FilterTargets onlyF2 (int slope, double hz, float res, bool fat = true)
{
    FilterTargets t;
    t.series = false; t.blend = 1; t.slope2 = slope; t.cut2 = cutFor (hz); t.res2 = res; t.fat = fat;
    return t;
}
}

TEST_CASE ("Filtro 1 passa-baixas: dois polos com Q de 0,65 na ressonancia minima (gravacao)", "[filtros]")
{
    const double fc = 1000, q = 0.65;
    for (double f : { 100.0, 500.0, 1000.0, 2000.0, 4000.0 })
    {
        // resposta analogica com a frequencia corrigida pela transformacao bilinear
        const double w = std::tan (kPi * f / kFs) / std::tan (kPi * fc / kFs);
        const double expected = toDb (1.0 / std::sqrt ((1 - w * w) * (1 - w * w) + w * w / (q * q)));
        INFO (f << " Hz");
        REQUIRE (gainDb (onlyF1 (Filter1Mode::Lo, fc, 0), f) == Approx (expected).margin (0.15));
    }
}

TEST_CASE ("Filtro 1: Hi, BP, BR e Peak", "[filtros]")
{
    const double fc = 1000;
    REQUIRE (gainDb (onlyF1 (Filter1Mode::Hi, fc, 0), 8000) == Approx (0.0).margin (0.3));
    REQUIRE (gainDb (onlyF1 (Filter1Mode::Hi, fc, 0), 125) - gainDb (onlyF1 (Filter1Mode::Hi, fc, 0), 62.5) == Approx (12.0).margin (0.5));

    REQUIRE (gainDb (onlyF1 (Filter1Mode::BP, fc, 0), fc) == Approx (0.0).margin (0.3));
    REQUIRE (gainDb (onlyF1 (Filter1Mode::BP, fc, 0), 125) - gainDb (onlyF1 (Filter1Mode::BP, fc, 0), 62.5) == Approx (6.0).margin (0.5));   // 6 dB por oitava

    REQUIRE (gainDb (onlyF1 (Filter1Mode::BR, fc, 0), fc) < -40);
    REQUIRE (gainDb (onlyF1 (Filter1Mode::BR, fc, 0), 60) == Approx (0.0).margin (0.3));

    REQUIRE (gainDb (onlyF1 (Filter1Mode::Peak, fc, 0), fc) == Approx (12.0).margin (0.5));
    REQUIRE (gainDb (onlyF1 (Filter1Mode::Peak, fc, 0), 50) == Approx (0.0).margin (0.5));

    // a ressonancia estreita a faixa em BP, BR e Peak
    for (auto m : { Filter1Mode::BP, Filter1Mode::Peak })
    {
        const double wide = gainDb (onlyF1 (m, fc, 0), fc) - gainDb (onlyF1 (m, fc, 0), 1500);
        const double narrow = gainDb (onlyF1 (m, fc, 0.7f), fc) - gainDb (onlyF1 (m, fc, 0.7f), 1500);
        REQUIRE (narrow > wide + 3);
    }
}

TEST_CASE ("Filtro 2: inclinacoes de 12, 18 e 24 dB por oitava", "[filtros]")
{
    for (int slope = 0; slope < 3; ++slope)
    {
        const auto t = onlyF2 (slope, 200, 0);
        INFO ("inclinacao " << slope);
        REQUIRE (gainDb (t, 30) == Approx (0.0).margin (0.7));
        REQUIRE (gainDb (t, 1600, 0.3) - gainDb (t, 3200, 0.3) == Approx (12.0 + 6.0 * slope).margin (1.0));
    }
}

TEST_CASE ("A ressonancia cria um pico crescente no corte", "[filtros]")
{
    for (int which : { 1, 2 })
    {
        double previous = -100;
        for (float r : { 0.0f, 0.25f, 0.5f, 0.75f, 0.9f })
        {
            const auto t = which == 1 ? onlyF1 (Filter1Mode::Lo, 1000, r) : onlyF2 (2, 1000, r);
            const double peak = gainDb (t, 1000, 0.002) - gainDb (t, 60, 0.002);
            INFO ("filtro " << which << " ressonancia " << r << " pico " << peak);
            REQUIRE (peak > previous);
            previous = peak;
        }
        REQUIRE (previous > 12);
    }
}

TEST_CASE ("Fat devolve os graves perdidos com a ressonancia", "[filtros]")
{
    const double thin = gainDb (onlyF2 (2, 1000, 0.7f, false), 50), fat = gainDb (onlyF2 (2, 1000, 0.7f, true), 50);
    REQUIRE (fat == Approx (0.0).margin (0.5));
    REQUIRE (thin < -7.0);
    REQUIRE (gainDb (onlyF2 (2, 1000, 0, false), 50) == Approx (0.0).margin (0.5));       // sem ressonancia, tanto faz
}

TEST_CASE ("Auto-oscilacao: com Flt Reset os filtros cantam na frequencia de corte", "[filtros]")
{
    for (int which : { 1, 2 })
    {
        auto p = plainPatch();
        p[P::FltOn] = 1; p[P::FltSeries] = 0; p[P::FltReset] = 1;
        p[P::Osc1On] = p[P::Osc2On] = p[P::Osc3On] = 0;
        p[P::FltBlend] = which == 1 ? -1.0f : 1.0f;
        p[which == 1 ? P::Flt1Cut : P::Flt2Cut] = knobFor (880);
        p[which == 1 ? P::Flt1Res : P::Flt2Res] = 1;
        const auto a = playNote (p, 60, 1.0);
        INFO ("filtro " << which);
        REQUIRE (rms (a.left, 24000) > 0.03);
        REQUIRE (peak (a.left) < 1.0);
        REQUIRE (std::fabs (cents (measureFrequency (a.left, kFs, 880, 9600), 880)) < 40);

        p[P::FltReset] = 0;             // sem o empurrao, comeca de um residuo minusculo e demora a crescer
        const auto b = playNote (p, 60, 0.02);
        REQUIRE (peak (b.left) < 0.3 * peak (a.left, 0, 960));
    }
}

TEST_CASE ("Filtro 2 oscila sozinho com ressonancia 0,77 e nao com 0,7", "[filtros][es2]")
{
    // Um preset real do ES2 tem os tres osciladores desligados e so faz som por causa desta oscilacao.
    auto p = plainPatch();
    p[P::Osc1On] = p[P::Osc2On] = p[P::Osc3On] = 0;
    p[P::FltOn] = 1; p[P::FltBlend] = 1; p[P::Flt2Slope] = 0; p[P::Flt2Fat] = 0; p[P::Flt2Cut] = 0.43f;
    p[P::Flt2Res] = 0.77f;
    REQUIRE (rms (playNote (p, 60, 2.0).left, 48000) > 0.02);
    p[P::Flt2Res] = 0.7f;
    REQUIRE (rms (playNote (p, 60, 2.0).left, 48000) < 1e-5);
}

TEST_CASE ("Filtros em paralelo: no meio do Blend os dois soam com ganho 1", "[filtros][es2]")
{
    // passa-baixas e passa-altas bem afastados: cada senoide passa por um so dos filtros
    FilterTargets t;
    t.series = false; t.blend = 0; t.mode1 = Filter1Mode::Hi; t.cut1 = cutFor (3000); t.slope2 = 2; t.cut2 = cutFor (300);
    REQUIRE (gainDb (t, 40) == Approx (0).margin (0.6));
    REQUIRE (gainDb (t, 15000) == Approx (0).margin (0.6));
    t.blend = 0.5f;                                                 // meio caminho: filtro 1 pela metade, filtro 2 inteiro
    REQUIRE (gainDb (t, 40) == Approx (0).margin (0.6));
    REQUIRE (gainDb (t, 15000) == Approx (-6).margin (0.6));
}

TEST_CASE ("Blend: nos extremos so um dos filtros atua", "[filtros]")
{
    for (bool series : { true, false })
    {
        FilterTargets t;
        t.series = series;
        t.mode1 = Filter1Mode::Lo; t.cut1 = cutFor (300); t.cut2 = cutFor (3000); t.slope2 = 2;
        const double f = 2000;
        t.blend = -1; const double first = gainDb (t, f);
        t.blend = 1;  const double second = gainDb (t, f);
        INFO ((series ? "serie" : "paralelo"));
        REQUIRE (first == Approx (gainDb (onlyF1 (Filter1Mode::Lo, 300, 0), f)).margin (0.3));
        REQUIRE (second == Approx (gainDb (onlyF2 (2, 3000, 0), f)).margin (0.3));
        t.blend = 0;
        const double both = gainDb (t, f);
        if (series) REQUIRE (both == Approx (first + second).margin (0.5));       // em serie, as atenuacoes se somam
        else REQUIRE (both > first + 10);                                         // em paralelo, domina o mais aberto
    }
}

TEST_CASE ("Drive satura e da ganho, sem transformar as ondas em quadradas", "[filtros][drive]")
{
    struct Result { double level, crest, third; };
    auto run = [] (bool series, int shape, float drive)
    {
        FilterTargets t;
        t.series = series; t.drive = drive;
        FilterSection f;
        f.snapTo (t, (float) kFs);
        std::vector<float> x (19200), none ((size_t) kTick);
        for (size_t i = 0; i < x.size(); ++i)
        {
            const double p = std::fmod (200.0 * (double) i / kFs, 1.0);
            x[i] = (float) (shape == 0 ? 0.77 * std::sin (2 * kPi * p) : (shape == 1 ? 1.0 - std::fabs (4.0 * p - 2.0) : 1.0 - 2.0 * p));
        }
        for (size_t i = 0; i + kTick <= x.size(); i += kTick) { f.setTargets (t, kTick, (float) kFs); f.process (kTick, x.data() + i, none.data()); }
        const double level = rms (x, 4800);
        return Result { toDb (level), peak (x, 4800) / level, toDb (toneAmplitude (x, kFs, 600, 4800) / toneAmplitude (x, kFs, 200, 4800)) };
    };
    for (bool series : { true, false })
        for (int shape : { 0, 1, 2 })               // senoide, triangulo e dente de serra
        {
            const auto off = run (series, shape, 0.0f);
            auto previous = off;
            for (float d : { 0.25f, 0.5f, 0.75f, 1.0f })
            {
                const auto now = run (series, shape, d);
                INFO ((series ? "serie" : "paralelo") << ", forma " << shape << ", drive " << d << ": " << now.level - off.level << " dB, crista " << now.crest << ", 3o harmonico " << now.third << " dB");
                REQUIRE (now.level > previous.level + 0.5);                     // cada passo soa um pouco mais alto...
                REQUIRE (now.level < off.level + 7.0);
                REQUIRE (now.crest < previous.crest);                           // ...e mais saturado...
                REQUIRE (now.crest > (shape == 0 ? 1.1 : 1.18));                // ...mas uma quadrada teria crista 1
                if (shape == 0) REQUIRE (now.third > previous.third + 0.5);
                previous = now;
            }
            REQUIRE (previous.level > off.level + 5.5);
            if (shape == 0) REQUIRE (previous.third < -11.5);                   // quadrada: -9,5 dB
        }
    REQUIRE (run (true, 0, 0.0f).third == Approx (-34).margin (5));             // gravacao: -38 dB em um caminho com um unico estagio
}

TEST_CASE ("Filtro aberto: as tres qualidades e as taxas altas tem os mesmos agudos", "[filtros][qualidade]")
{
    // nivel do harmonico perto de "hz" com o filtro todo aberto, em relacao ao filtro desligado
    auto loss = [] (Quality quality, double fs, double hz)
    {
        auto level = [&] (float on)
        {
            auto p = plainPatch();
            p[P::Osc1Wave] = 2; p[P::Aliasing] = 0; p[P::FltOn] = on;
            Session s (p, fs);
            s.engine.setQuality (quality);
            s.engine.reset();
            s.engine.noteOn (57, 1.0f);
            const auto a = s.render (1.0);
            const double f0 = noteToHz (57);
            return toDb (toneAmplitude (a.left, fs, std::round (hz / f0) * f0, 4800, 32768) / toneAmplitude (a.left, fs, f0, 4800, 32768));
        };
        return level (1.0f) - level (0.0f);
    };
    for (double fs : { 44100.0, 48000.0, 96000.0 })
        for (auto q : { Quality::Default, Quality::HQ })
        {
            INFO (fs << " Hz, qualidade " << (int) q);
            REQUIRE (loss (q, fs, 10000) > -3.2);                               // a saturacao do filtro ja tira 1,5 dB de uma serra a toda
            REQUIRE (loss (q, fs, 15000) > -5.0);
            REQUIRE (loss (q, fs, 18000) > -6.5);
        }
    REQUIRE (loss (Quality::HQ, 44100, 20000) > -7.0);                          // antes da correcao: -18 dB
}

TEST_CASE ("FM do filtro 2: a senoide do oscilador 1 cria bandas laterais", "[filtros][fm]")
{
    auto p = plainPatch();
    p[P::FltOn] = 1; p[P::FltSeries] = 0; p[P::FltBlend] = 1;
    p[P::Osc1Wave] = 5; p[P::Osc2Wave] = 0; p[P::Osc2Coarse] = 19;       // oscilador 2 puro, inarmonico
    p[P::point (0, P::PtMixX)] = 0; p[P::point (0, P::PtMixY)] = 0.5f;
    p[P::Flt2Cut] = knobFor (800);
    const double f1 = noteToHz (45), f2 = noteToHz (64);
    auto side = [&] (float fm)
    {
        p[P::Flt2Fm] = fm;
        const auto a = playNote (p, 45, 0.95);
        return toDb (toneAmplitude (a.left, kFs, f2 + f1, 4800, 38400) / toneAmplitude (a.left, kFs, f2, 4800, 38400));
    };
    REQUIRE (side (0.0f) < -60);
    REQUIRE (side (0.3f) > -30);
}

TEST_CASE ("Botao Filter desligado deixa o som dos osciladores intacto", "[filtros]")
{
    auto p = plainPatch();
    p[P::Flt1Cut] = p[P::Flt2Cut] = knobFor (40); p[P::FltDrive] = 1;
    p[P::FltOn] = 0;
    const auto off = playNote (p, 57, 0.2);
    auto q = plainPatch();
    REQUIRE (off.left == playNote (q, 57, 0.2).left);
    p[P::FltOn] = 1;
    REQUIRE (rms (playNote (p, 57, 0.2).left, 4800) < 0.1 * rms (off.left, 4800));
}

TEST_CASE ("Filtros continuam estaveis com modulacao violenta", "[filtros][estabilidade]")
{
    Random rng (77);
    for (bool bands : { false, true })                  // com a ressonancia automatica e com os formatos fixos, que somam ate 30 dB
        for (double fs : { 44100.0, 192000.0 })
        for (int trial = 0; trial < 60; ++trial)
        {
            FilterSection f;
            FilterTargets t;
            f.snapTo (t, (float) fs);
            float x[kTick], s[kTick];
            double top = 0;
            for (int i = 0; i < 400; ++i)
            {
                if (i % 5 == 0)
                {
                    t.series = rng.uni() > 0.5f; t.fat = rng.uni() > 0.5f;
                    t.mode1 = (Filter1Mode) (int) (rng.uni() * 5); t.slope2 = (int) (rng.uni() * 3);
                    t.blend = rng.bi(); t.drive = rng.uni(); t.cut1 = rng.bi() * 1.5f; t.cut2 = rng.bi() * 1.5f;
                    t.res1 = rng.uni(); t.res2 = rng.uni(); t.fm = rng.uni();
                    if (bands) for (auto& b : t.band) b = (ResonanceBand) (int) (rng.uni() * 4);
                }
                for (int k = 0; k < kTick; ++k) { x[k] = 4.0f * rng.bi(); s[k] = rng.bi(); }
                f.setTargets (t, kTick, (float) fs);
                f.process (kTick, x, s);
                for (float v : x) { REQUIRE (std::isfinite (v)); top = std::max (top, (double) std::fabs (v)); }
            }
            REQUIRE (top < (bands ? 400 : 200));        // entrada quatro vezes maior que a dos osciladores, com drive e ressonancia no maximo
        }
}
