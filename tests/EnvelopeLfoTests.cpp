// Parte 4: envelopes e LFOs.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "TestTools.h"
#include "dsp/Lfo.h"

using namespace es3;
using namespace es3::test;
using Catch::Approx;

namespace
{
constexpr float kStep = kTick / 48000.0f;

template <typename Env>
float run (Env& e, const EnvTimes& t, double seconds)
{
    for (double at = 0; at < seconds - 1e-9; at += kStep) e.advance (t, kStep);
    return e.value();
}
}

TEST_CASE ("ENV 2/3: tempos de ataque, decaimento, sustentacao e soltura", "[envelopes]")
{
    Envelope23 e;
    EnvTimes t { .attack = 0.1f, .decay = 0.2f, .sustain = 0.4f, .release = 0.3f };
    e.trigger (true);
    REQUIRE (run (e, t, 0.05) == Approx (0.5).margin (0.01));       // ataque linear
    REQUIRE (run (e, t, 0.05) == Approx (1.0).margin (0.01));
    // decaimento e soltura: no tempo ajustado faltam 20 dB (um decimo do caminho); no dobro dele, chegou
    REQUIRE (run (e, t, 0.2) == Approx (0.4 + 0.6 * 0.0909).margin (0.003));
    run (e, t, 0.202);
    REQUIRE (e.value() == 0.4f);
    REQUIRE (run (e, t, 1.0) == 0.4f);
    e.release();
    REQUIRE (run (e, t, 0.3) == Approx (0.4 * 0.0909).margin (0.003));
    run (e, t, 0.302);
    REQUIRE (e.value() == 0.0f);
    REQUIRE (e.idle());
}

TEST_CASE ("ENV 2/3: tempo de sustentacao cai para zero ou sobe para o maximo", "[envelopes]")
{
    EnvTimes t { .attack = 0.0f, .decay = 0.0f, .sustain = 0.5f, .release = 0.1f };
    const float half = 0.5f;                               // posicao: (1 - 0,5)^4 * 10 s = 625 ms para o curso inteiro
    for (float direction : { -1.0f, 1.0f })
    {
        Envelope23 e;
        t.sustainTime = direction * half;
        e.trigger (true);
        REQUIRE (run (e, t, 0.156) == Approx (0.5 + direction * 0.25).margin (0.01));
        REQUIRE (run (e, t, 0.2) == Approx (direction > 0 ? 1.0 : 0.0).margin (1e-6));
        REQUIRE_FALSE (e.idle());                          // a voz continua ate a tecla ser solta
    }
}

TEST_CASE ("ENV 2/3: ao disparar de novo parte do nivel atual", "[envelopes]")
{
    Envelope23 e;
    EnvTimes t { .attack = 0.1f, .decay = 0.1f, .sustain = 0.6f, .release = 0.5f };
    e.trigger (true);
    run (e, t, 0.3);
    e.trigger (false);
    REQUIRE (e.value() == Approx (0.6f));
    REQUIRE (run (e, t, 0.041) == Approx (1.0).margin (0.02));
}

TEST_CASE ("ENV 1: Decay cai com a tecla presa; Release espera a soltura", "[envelopes]")
{
    auto advance = [] (Envelope1& e, bool releaseType, double seconds)
    { for (double at = 0; at < seconds; at += kStep) e.advance (0.05f, 0.1f, releaseType, kStep); return e.value(); };
    Envelope1 d;
    d.trigger (true);
    advance (d, false, 0.05);
    REQUIRE (d.value() > 0.95f);
    REQUIRE (advance (d, false, 0.22) == 0.0f);

    Envelope1 r;
    r.trigger (true);
    REQUIRE (advance (r, true, 0.5) == 1.0f);
    r.release();
    REQUIRE (advance (r, true, 0.1) == Approx (0.09).margin (0.01));
    REQUIRE (advance (r, true, 0.12) == 0.0f);
}

TEST_CASE ("O ataque da ENV 3 varia com a velocity entre os dois ajustes", "[envelopes][midi]")
{
    auto p = plainPatch();
    p[P::Osc1Wave] = 3;
    p[P::Aliasing] = 0;                       // picos iguais em todos os ciclos
    p[P::Env3AtkMin] = 10; p[P::Env3AtkMax] = 210;
    auto riseTime = [&] (float velocity)
    {
        const auto a = playNote (p, 72, 0.4, 48000, velocity);
        const double top = peak (a.left, 14400);
        size_t i = 0;
        while (i < a.size() && std::fabs (a.left[i]) < 0.95 * top) ++i;
        return (double) i / 48000;
    };
    REQUIRE (riseTime (1.0f) == Approx (0.0095).margin (0.003));
    REQUIRE (riseTime (0.5f) == Approx (0.105).margin (0.01));
    REQUIRE (riseTime (0.01f) == Approx (0.198).margin (0.015));
}

TEST_CASE ("LFO: formas de onda", "[lfo]")
{
    auto sample = [] (LfoWave w, double phase, float asym = 0, float curve = 0) { Lfo l; l.restart(); l.advance (phase); return l.value (w, asym, curve); };
    REQUIRE (sample (LfoWave::Triangle, 0.0) == Approx (0).margin (1e-5));
    REQUIRE (sample (LfoWave::Triangle, 0.25) == Approx (1));
    REQUIRE (sample (LfoWave::Triangle, 0.75) == Approx (-1));
    REQUIRE (sample (LfoWave::SawDown, 0.01) == Approx (0.98));
    REQUIRE (sample (LfoWave::SawUp, 0.01) == Approx (-0.98));
    REQUIRE (sample (LfoWave::SquareUni, 0.2) == 1.0f);
    REQUIRE (sample (LfoWave::SquareUni, 0.7) == 0.0f);
    REQUIRE (sample (LfoWave::SquareBi, 0.7) == -1.0f);

    // assimetria e curvatura (alvos Lfo1Asym e Lfo1Curve)
    REQUIRE (sample (LfoWave::Triangle, 0.02, -1.0f) > 0.95f);
    REQUIRE (sample (LfoWave::SquareBi, 0.7, 0.8f) == 1.0f);
    REQUIRE (sample (LfoWave::Triangle, 0.125, 0, 1.0f) > 0.7f);
    REQUIRE (sample (LfoWave::Triangle, 0.125, 0, -1.0f) < 0.3f);
    for (int w = 0; w < 7; ++w)
        for (float asym : { -1.0f, -0.4f, 0.0f, 0.7f, 1.0f })
            for (float curve : { -1.0f, 0.0f, 0.5f, 1.0f })
            {
                Lfo l; l.restart();
                float previous = l.value ((LfoWave) w, asym, curve);
                for (int i = 0; i < 400; ++i)
                {
                    l.advance (0.01);
                    const float v = l.value ((LfoWave) w, asym, curve);
                    REQUIRE (std::isfinite (v));
                    REQUIRE (std::fabs (v) <= 1.0001f);
                    if (w == (int) LfoWave::RandomSmooth) REQUIRE (std::fabs (v - previous) < 0.08f);     // sem degraus
                    previous = v;
                }
            }
}

TEST_CASE ("LFO: valores aleatorios mudam uma vez por ciclo", "[lfo]")
{
    Lfo l; l.seed (99); l.restart();
    std::vector<float> held;
    for (int c = 0; c < 50; ++c)
    {
        const float v = l.value (LfoWave::RandomStep);
        l.advance (0.5);
        REQUIRE (l.value (LfoWave::RandomStep) == v);
        l.advance (0.5);
        held.push_back (v);
    }
    int changes = 0;
    for (size_t i = 1; i < held.size(); ++i) changes += held[i] != held[i - 1] ? 1 : 0;
    REQUIRE (changes >= 48);
}

namespace
{
// Volume ao longo do tempo com um LFO ligado ao alvo Amp.
std::vector<double> tremolo (Patch p, Source source, double seconds, double bpm = 120, double window = 0.005)
{
    p[P::Osc1Wave] = 3;
    p[P::router (4, P::RTarget)] = (float) (int) Target::Amp;
    p[P::router (4, P::RSource)] = (float) (int) source;
    p[P::router (4, P::RInt)] = 1.0f;
    Session s (p);
    s.engine.setTempo (bpm);
    s.engine.noteOn (84, 1.0f);
    const auto a = s.render (seconds);
    std::vector<double> v;
    const size_t w = (size_t) (window * 48000);
    for (size_t i = 0; i + w <= a.size(); i += w) v.push_back (rms (a.left, i, w));
    return v;
}

double periodOf (const std::vector<double>& v, double window)
{
    double mean = 0;
    for (double x : v) mean += x / (double) v.size();
    std::vector<size_t> up;
    for (size_t i = 1; i < v.size(); ++i) if (v[i - 1] < mean && v[i] >= mean) up.push_back (i);
    return up.size() < 2 ? 0.0 : (double) (up.back() - up.front()) / (double) (up.size() - 1) * window;
}
}

TEST_CASE ("LFO 1 e LFO 2: frequencia livre e sincronia com o andamento", "[lfo]")
{
    auto p = plainPatch();
    p[P::Lfo1Rate] = lfoRatePosition (5.0f);
    REQUIRE (periodOf (tremolo (p, Source::Lfo1, 2.0), 0.005) == Approx (0.2).margin (0.004));
    p[P::Lfo2Rate] = lfoRatePosition (4.0f);
    REQUIRE (periodOf (tremolo (p, Source::Lfo2, 2.0), 0.005) == Approx (0.25).margin (0.004));

    float pos = 0;
    REQUIRE (textToValue (P::Lfo2Rate, "1/8", pos));
    p[P::Lfo2Rate] = pos;
    REQUIRE (periodOf (tremolo (p, Source::Lfo2, 2.0, 120), 0.005) == Approx (0.25).margin (0.004));
    REQUIRE (periodOf (tremolo (p, Source::Lfo2, 3.0, 90), 0.005) == Approx (1.0 / 3).margin (0.005));

    // DC: o LFO parado entrega um nivel constante
    p[P::Lfo2Rate] = 0;
    const auto dc = tremolo (p, Source::Lfo2, 0.5);
    REQUIRE (dc[20] == Approx (2 * tremolo (plainPatch(), Source::Off, 0.5)[20]).epsilon (0.02));
}

TEST_CASE ("LFO 1: EG faz a modulacao entrar ou sair aos poucos e reinicia a cada nota", "[lfo]")
{
    auto depth = [] (const std::vector<double>& v, size_t from, size_t count)
    {
        double lo = 1e9, hi = 0;
        for (size_t i = from; i < from + count; ++i) { lo = std::min (lo, v[i]); hi = std::max (hi, v[i]); }
        return (hi - lo) / (hi + lo);
    };
    auto p = plainPatch();
    p[P::Lfo1Rate] = lfoRatePosition (10.0f);
    p[P::Lfo1Eg] = positionFromTime (1000.0f);         // atraso
    auto v = tremolo (p, Source::Lfo1, 1.6);
    REQUIRE (depth (v, 4, 20) < 0.2);
    REQUIRE (depth (v, 240, 40) > 0.85);
    p[P::Lfo1Eg] = -positionFromTime (1000.0f);        // decaimento
    v = tremolo (p, Source::Lfo1, 1.6);
    REQUIRE (depth (v, 4, 20) > 0.7);
    REQUIRE (depth (v, 240, 40) < 0.02);
}
