// Parte 6: Distortion, Chorus, Flanger e Phaser.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "TestTools.h"

using namespace es3;
using namespace es3::test;
using Catch::Approx;

namespace
{
constexpr double kFs = 48000.0;
Patch sinePatch() { auto p = plainPatch(); p[P::Osc1Wave] = 5; return p; }

double side (const Audio& a)      // diferenca entre os canais
{
    double s = 0;
    for (size_t i = 4800; i < a.size(); ++i) s += std::pow ((double) a.left[i] - a.right[i], 2);
    return std::sqrt (s / (double) (a.size() - 4800));
}
}

TEST_CASE ("Com Distortion e Intensity em zero os efeitos nao tocam no som", "[efeitos]")
{
    auto p = sinePatch();
    const auto clean = playNote (p, 57, 0.4);
    for (int type = 0; type < 3; ++type)
    {
        p[P::ModFxType] = (float) type; p[P::ModFxSpeed] = 1; p[P::DistHard] = 1; p[P::DistTone] = 0;
        REQUIRE (playNote (p, 57, 0.4).left == clean.left);
    }
}

TEST_CASE ("Distortion: Soft gera harmonicos pares e impares; Hard satura mais; Tone escurece", "[efeitos][distortion]")
{
    auto measure = [] (float amount, bool hard, float tone, int note = 57)
    {
        auto p = sinePatch();
        p[P::DistAmount] = amount; p[P::DistHard] = hard; p[P::DistTone] = tone;
        const auto a = playNote (p, note, 0.95);
        std::array<double, 12> h {};
        for (int k = 1; k <= 12; ++k) h[(size_t) k - 1] = toneAmplitude (a.left, kFs, noteToHz (note) * k, 4800, 38400);
        return h;
    };
    const auto low = measure (0.4f, false, 1), high = measure (1, false, 1), fuzz = measure (1, true, 1);
    REQUIRE (toDb (low[1] / low[0]) > -45);                         // segundo harmonico: assimetria da valvula
    REQUIRE (toDb (high[2] / high[0]) > toDb (low[2] / low[0]) + 6);
    REQUIRE (toDb (fuzz[1] / fuzz[0]) < -45);                       // recorte quase simetrico
    REQUIRE (toDb (fuzz[2] / fuzz[0]) > -12);
    // Tone vai de 2 a 20 kHz: em 880 Hz, o 9o harmonico (7,9 kHz) fica bem mais fraco com o botao no minimo
    const auto bright = measure (1, true, 1, 81), dark = measure (1, true, 0, 81);
    REQUIRE (toDb (dark[8] / dark[0]) < toDb (bright[8] / bright[0]) - 6);
    // o ganho vai ate 20 dB, mas o volume muda pouco: a saida desce com metade do ganho
    const auto clean = measure (0, false, 1);
    REQUIRE (std::fabs (toDb (high[0] / clean[0])) < 6);
    REQUIRE (std::fabs (toDb (low[0] / clean[0])) < 4);
}

TEST_CASE ("Distortion nao deixa nivel continuo", "[efeitos][distortion]")
{
    auto p = sinePatch();
    p[P::DistAmount] = 0.7f;
    const auto a = playNote (p, 57, 1.5);
    double mean = 0;
    const size_t n = (size_t) std::lround (kFs / 220.0 * 220);
    for (size_t i = a.size() - n; i < a.size(); ++i) mean += a.left[i];
    REQUIRE (std::fabs (mean / (double) n) < 0.002);
}

TEST_CASE ("Chorus, Flanger e Phaser modulam o som e abrem o estereo", "[efeitos][modulacao]")
{
    for (int type = 0; type < 3; ++type)
    {
        auto p = plainPatch();
        p[P::ModFxType] = (float) type;
        p[P::ModFxSpeed] = 0.6f;
        const auto dry = playNote (p, 57, 1.0);
        double previous = side (dry);
        REQUIRE (previous < 1e-7);
        for (float amount : { 0.15f, 1.0f })
        {
            p[P::ModFxIntensity] = amount;
            const auto a = playNote (p, 57, 1.0);
            INFO ("efeito " << type << " intensidade " << amount);
            REQUIRE (side (a) > 0.01);
            REQUIRE (allFinite (a.left));
            REQUIRE (peak (a.left) < 1.1);
            REQUIRE (std::fabs (toDb (rms (a.left, 9600) / rms (dry.left, 9600))) < 4.0);     // volume parecido
        }
    }
}

TEST_CASE ("Speed controla a velocidade do efeito", "[efeitos][modulacao]")
{
    auto wobble = [] (float speed)
    {
        auto p = plainPatch();
        p[P::Osc1Wave] = 5;
        p[P::ModFxType] = 1; p[P::ModFxIntensity] = 0.6f; p[P::ModFxSpeed] = speed;
        const auto a = playNote (p, 81, 3.0);
        std::vector<double> level;
        for (size_t i = 4800; i + 480 < a.size(); i += 480) level.push_back (rms (a.left, i, 480));
        double change = 0;
        for (size_t i = 1; i < level.size(); ++i) change += std::fabs (level[i] - level[i - 1]);
        return change;
    };
    REQUIRE (wobble (0.8f) > 3 * wobble (0.3f));
    REQUIRE (fxSpeedHz (0) == Approx (0.1));
    REQUIRE (fxSpeedHz (1) == Approx (10));
}

TEST_CASE ("Trocar de efeito ou girar os controles durante a nota nao estala", "[efeitos][estabilidade]")
{
    auto p = sinePatch();
    p[P::ModFxIntensity] = 0.7f; p[P::DistAmount] = 0.2f;
    Session s (p);
    s.engine.noteOn (45, 1.0f);
    s.render (0.3);
    std::vector<float> all;
    for (int i = 0; i < 24; ++i)
    {
        p[P::ModFxType] = (float) (i % 3);
        p[P::ModFxIntensity] = i % 4 == 3 ? 0.0f : 0.8f;
        p[P::DistAmount] = i % 5 == 4 ? 0.0f : 0.3f;
        p[P::DistHard] = i % 7 > 3 ? 1.0f : 0.0f;
        p[P::Volume] = i % 2 ? -6.0f : 0.0f;
        s.engine.setPatch (p);
        const auto a = s.render (0.05);
        all.insert (all.end(), a.left.begin(), a.left.end());
    }
    // a segunda diferenca denuncia degraus; a senoide de 110 Hz com harmonicos fica bem abaixo disso
    double worst = 0;
    for (size_t i = 2; i < all.size(); ++i) worst = std::max (worst, (double) std::fabs (all[i] - 2 * all[i - 1] + all[i - 2]));
    INFO ("maior degrau: " << worst);
    REQUIRE (worst < 0.02);
}
