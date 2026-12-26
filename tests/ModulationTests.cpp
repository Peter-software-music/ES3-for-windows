// Parte 5: Router (matriz de modulacao) e envelope vetorial. Cada teste mede o audio, nao so os numeros.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "TestTools.h"
#include "dsp/VectorEnvelope.h"

using namespace es3;
using namespace es3::test;
using Catch::Approx;

namespace
{
constexpr double kFs = 48000.0;

void route (Patch& p, int slot, Target t, Source s, float amount, Source via = Source::Off, float viaAmount = 0.0f)
{
    p[P::router (slot, P::RTarget)] = (float) (int) t;
    p[P::router (slot, P::RSource)] = (float) (int) s;
    p[P::router (slot, P::RVia)] = (float) (int) via;
    p[P::router (slot, P::RInt)] = amount;
    p[P::router (slot, P::RViaInt)] = viaAmount;
}

Patch sinePatch() { auto p = plainPatch(); p[P::Osc1Wave] = 5; return p; }

double pitchOf (const Patch& p, double expectedNote, int note = 60, const std::function<void (Engine&)>& setup = {})
{
    Session s (p);
    if (setup) { setup (s.engine); s.render (0.2); }
    s.engine.noteOn (note, 1.0f);
    const auto a = s.render (0.6);
    return cents (measureFrequency (a.left, kFs, noteToHz (expectedNote), 4800, 8192, 512), noteToHz (60));
}
}

TEST_CASE ("Todo alvo do Router altera o audio e nenhum quebra o motor", "[modulacao]")
{
    // um patch em que todos os alvos tem o que modificar
    auto base = [] (Target t)
    {
        Patch p;
        p[P::OscStart] = 1;
        p[P::Osc1Wave] = 8; p[P::Osc2Wave] = 8; p[P::Osc3Wave] = 7;
        p[P::point (0, P::PtMixX)] = 0.66f; p[P::point (0, P::PtMixY)] = 0.5f;
        p[P::FltSeries] = 0; p[P::Flt1Cut] = 0.5f; p[P::Flt2Cut] = 0.55f; p[P::Flt1Res] = 0.4f; p[P::Flt2Res] = 0.4f; p[P::Flt2Fm] = 0.2f;
        p[P::SineLevel] = 0.3f;
        p[P::Env2Dec] = 100; p[P::Env2Sus] = 0.5f; p[P::Env3Dec] = 100; p[P::Env3Sus] = 0.5f; p[P::Env3Rel] = 100; p[P::Env2Rel] = 100;
        p[P::Env2AtkMin] = p[P::Env2AtkMax] = p[P::Env3AtkMin] = p[P::Env3AtkMax] = 20;
        p[P::Lfo1Rate] = lfoRatePosition (6);
        p[P::Glide] = 50;
        route (p, 1, Target::Cut12, Source::Env2, 0.3f);
        route (p, 2, Target::Pitch3, Source::Lfo1, 0.2f);
        if (t >= Target::Osc1WaveB && t <= Target::Osc3WaveB) for (int o = 0; o < 3; ++o) { p[P::osc (o, P::OWave)] = 0; p[P::osc (o, P::ODigi)] = 30; }
        if (t == Target::OscWaveB) for (int o = 0; o < 3; ++o) { p[P::osc (o, P::OWave)] = 0; p[P::osc (o, P::ODigi)] = 30; }
        if (t >= Target::OscWaveB && t <= Target::Osc3WaveB) route (p, 3, Target::OscWaves, Source::Max, 0.0035f);     // entre duas ondas
        return p;
    };
    auto play = [] (const Patch& p)
    {
        Session s (p);
        s.engine.noteOn (45, 0.8f); auto a = s.render (0.25);
        s.engine.noteOff (45); s.engine.noteOn (52, 0.8f);
        const auto b = s.render (0.2);
        a.left.insert (a.left.end(), b.left.begin(), b.left.end());
        a.left.insert (a.left.end(), b.right.begin(), b.right.end());
        return a.left;
    };
    for (int t = 1; t < kNumTargets; ++t)
    {
        auto p = base ((Target) t);
        const auto before = play (p);
        route (p, 6, (Target) t, Source::Max, 0.5f);
        const auto after = play (p);
        INFO ("alvo " << targetNames()[(size_t) t]);
        REQUIRE (allFinite (after));
        double difference = 0;
        for (size_t i = 0; i < before.size(); ++i) difference = std::max (difference, (double) std::fabs (after[i] - before[i]));
        REQUIRE (difference > 0.002);
        REQUIRE (peak (after) < 6.0);

        p[P::router (6, P::RBypass)] = 1;          // bypass devolve o som original, bit a bit
        REQUIRE (play (p) == before);
    }
}

TEST_CASE ("Toda fonte do Router entrega o valor esperado", "[modulacao]")
{
    // a fonte desloca a afinacao em ate +-1200 cents (intensidade 0,76); a afinacao medida revela o valor
    auto value = [] (Source src, const std::function<void (Engine&)>& setup = {}, int note = 60, const std::function<void (Patch&)>& edit = {})
    {
        auto p = sinePatch();
        p[P::BendUp] = 0;
        route (p, 4, Target::Pitch123, src, 0.76f);
        if (edit) edit (p);
        double expected = 0;             // procura a afinacao aproximada pela contagem de ciclos
        {
            Session s (p);
            if (setup) { setup (s.engine); s.render (0.2); }
            s.engine.noteOn (note, 0.5f);
            const auto a = s.render (0.6);
            int crossings = 0;
            for (size_t i = 9601; i < 28800; ++i) crossings += a.left[i - 1] < 0 && a.left[i] >= 0 ? 1 : 0;
            expected = measureFrequency (a.left, kFs, crossings / 0.4, 9600, 8192, 256);
        }
        return cents (expected, noteToHz (note)) / 1200.0;
    };
    REQUIRE (value (Source::Max) == Approx (1).margin (0.005));
    REQUIRE (value (Source::Velo) == Approx (0.5).margin (0.005));
    REQUIRE (value (Source::Kybd, {}, 90) == Approx (0.5).margin (0.005));          // +-1 em +-5 oitavas de C3
    REQUIRE (value (Source::Kybd, {}, 30) == Approx (-0.5).margin (0.005));
    REQUIRE (value (Source::ModWhl, [] (Engine& e) { e.controller (1, 127); }) == Approx (1).margin (0.16));      // o vibrato padrao tambem reage
    REQUIRE (value (Source::Bender, [] (Engine& e) { e.pitchBend (-0.5f); }) == Approx (-0.5).margin (0.005));
    REQUIRE (value (Source::Touch, [] (Engine& e) { e.channelPressure (0.25f); }) == Approx (0.25).margin (0.005));
    REQUIRE (value (Source::Touch, [] (Engine& e) { e.polyPressure (60, 0.75f); }) == Approx (0.75).margin (0.005));
    REQUIRE (value (Source::Touch, [] (Engine& e) { e.polyPressure (61, 0.75f); }) == Approx (0.0).margin (0.005));
    REQUIRE (value (Source::WhlTouch, [] (Engine& e) { e.channelPressure (0.4f); }) == Approx (0.4).margin (0.005));
    REQUIRE (value (Source::Env3) == Approx (1).margin (0.005));
    REQUIRE (value (Source::Env2, {}, 60, [] (Patch& p) { p[P::Env2Dec] = 0; p[P::Env2Sus] = 0.3f; }) == Approx (0.3).margin (0.005));
    REQUIRE (value (Source::Env1, {}, 60, [] (Patch& p) { p[P::Env1Release] = 1; }) == Approx (1).margin (0.005));
    REQUIRE (value (Source::Lfo1, {}, 60, [] (Patch& p) { p[P::Lfo1Rate] = 0; }) == Approx (1).margin (0.005));
    REQUIRE (value (Source::Lfo2, {}, 60, [] (Patch& p) { p[P::Lfo2Rate] = 0; }) == Approx (1).margin (0.005));
    REQUIRE (value (Source::PadX, {}, 60, [] (Patch& p) { p[P::point (0, P::PtPadX)] = -0.6f; }) == Approx (-0.6).margin (0.005));
    REQUIRE (value (Source::PadY, {}, 60, [] (Patch& p) { p[P::point (0, P::PtPadY)] = 0.8f; }) == Approx (0.8).margin (0.005));
    for (int i = 0; i < kNumCtrlSlots; ++i)
    {
        const int number = (int) spec (P::CtrlA + i).def;
        REQUIRE (value ((Source) ((int) Source::CtrlA + i), [&] (Engine& e) { e.controller (number, 64); }) == Approx (64 / 127.0).margin (0.006));
    }
    REQUIRE (std::fabs (value (Source::RndN01)) <= 1.0);
}

TEST_CASE ("RndN01 e sorteado a cada nota; as notas diferem entre si", "[modulacao]")
{
    auto p = sinePatch();
    route (p, 4, Target::Amp, Source::RndN01, 0.9f);
    Session s (p);
    std::vector<double> levels;
    for (int i = 0; i < 6; ++i)
    {
        s.engine.noteOn (60, 1.0f);
        levels.push_back (rms (s.render (0.1).left, 960));
        s.engine.noteOff (60);
        s.render (0.05);
    }
    std::sort (levels.begin(), levels.end());
    REQUIRE (levels.back() > levels.front() * 1.2);
}

TEST_CASE ("Side chain: o nivel da entrada auxiliar vira modulacao", "[modulacao]")
{
    auto p = sinePatch();
    route (p, 4, Target::Amp, Source::SideCh, 1.0f);
    Session s (p);
    s.engine.noteOn (69, 1.0f);
    std::vector<float> l (24000), r (24000), side (24000);
    s.engine.render (l.data(), r.data(), 24000);
    const double quiet = rms (l, 12000);
    for (size_t i = 0; i < side.size(); ++i) side[i] = (float) std::sin (0.05 * (double) i);
    s.engine.render (l.data(), r.data(), 24000, side.data(), side.data());
    REQUIRE (rms (l, 12000) / quiet == Approx (2.0).epsilon (0.05));
}

TEST_CASE ("Router: via, inversao e tabela de afinacao do manual", "[modulacao][manual]")
{
    auto p = sinePatch();
    for (auto [amount, expected] : { std::pair { 0.08f, 10.0 }, { 0.20f, 50.0 }, { 0.28f, 100.0 }, { 0.36f, 200.0 }, { 0.76f, 1200.0 }, { 1.0f, 3600.0 }, { -0.36f, -200.0 } })
    {
        route (p, 4, Target::Pitch123, Source::Max, amount);
        REQUIRE (pitchOf (p, 60 + expected / 100) == Approx (expected).margin (0.1));
    }

    // via: do valor inferior (controle no minimo) ao superior (no maximo)
    route (p, 4, Target::Pitch123, Source::Max, 0.0f, Source::CtrlA, 0.36f);
    REQUIRE (pitchOf (p, 60) == Approx (0).margin (0.1));
    REQUIRE (pitchOf (p, 62, 60, [] (Engine& e) { e.controller (4, 127); }) == Approx (200).margin (0.2));
    p[P::router (4, P::RInv)] = 1;
    REQUIRE (pitchOf (p, 62) == Approx (200).margin (0.2));
    REQUIRE (pitchOf (p, 60, 60, [] (Engine& e) { e.controller (4, 127); }) == Approx (0).margin (0.2));
}

TEST_CASE ("Kybd em Cut 1+2 com intensidade 0,5 acompanha a afinacao", "[modulacao][manual]")
{
    // auto-oscilacao do filtro 1 afinada em C3: com esse ajuste ela toca a escala
    auto p = plainPatch();
    p[P::FltOn] = 1; p[P::FltSeries] = 0; p[P::FltBlend] = -1; p[P::FltReset] = 1; p[P::Flt1Res] = 1;
    p[P::Osc1On] = p[P::Osc2On] = p[P::Osc3On] = 0;
    p[P::Flt1Cut] = knobFromCut ((float) (std::log2 (noteToHz (60) / 20) / 10));
    route (p, 2, Target::Cut12, Source::Kybd, 0.5f);
    for (int note : { 48, 60, 72, 84 })
    {
        const auto a = playNote (p, note, 0.9);
        INFO ("nota " << note);
        REQUIRE (std::fabs (cents (measureFrequency (a.left, kFs, noteToHz (note), 9600), noteToHz (note))) < 5);
    }
}

TEST_CASE ("OscLScle: 0 emudece e 1 soma 12 dB antes do filtro", "[modulacao][manual]")
{
    auto p = sinePatch();
    const double normal = rms (playNote (p, 60, 0.3).left, 4800);
    route (p, 4, Target::OscLScle, Source::Max, 1.0f);
    REQUIRE (toDb (rms (playNote (p, 60, 0.3).left, 4800) / normal) == Approx (12.04).margin (0.05));
    route (p, 4, Target::OscLScle, Source::Max, 0.0f);
    REQUIRE (peak (playNote (p, 60, 0.3).left, 4800) < 1e-6);
}

TEST_CASE ("Alvos escalados: +1 multiplica por 10 e -1 por 0,04", "[modulacao][manual]")
{
    auto decayTime = [] (float amount)
    {
        auto p = plainPatch();
        p[P::Osc1Wave] = 3; p[P::Env3Dec] = 50; p[P::Env3Sus] = 0;      // o nivel chega a zero no dobro do tempo
        route (p, 4, Target::Env3Dec, Source::Max, amount);
        const auto a = playNote (p, 96, 1.5);
        size_t last = 0;
        for (size_t i = 0; i < a.size(); ++i) if (std::fabs (a.left[i]) > 1e-5f) last = i;
        return (double) last / kFs;
    };
    REQUIRE (decayTime (0.0f) == Approx (0.1).margin (0.003));
    REQUIRE (decayTime (1.0f) == Approx (1.0).margin (0.02));
    REQUIRE (decayTime (-1.0f) == Approx (0.004).margin (0.0015));
}

TEST_CASE ("Pan move o som entre os canais", "[modulacao]")
{
    auto p = sinePatch();
    route (p, 4, Target::Pan, Source::Max, 1.0f);
    const auto a = playNote (p, 60, 0.2);
    REQUIRE (peak (a.left, 4800) < 1e-6);
    REQUIRE (peak (a.right, 4800) > 0.1);
}

// ------------------------------------------------------------------------------------- envelope vetorial
namespace
{
VectorSettings fivePoints()
{
    VectorSettings s;
    s.count = 5; s.sustain = 3; s.loop = 1;
    for (int i = 0; i < 5; ++i)
    {
        s.seconds[i] = i == 0 ? 0.0 : 0.1;
        s.points[i].padX = (float) i * 0.1f;            // a posicao revela onde o envelope esta
        s.points[i].mixX = 1.0f - 0.1f * (float) i;
    }
    return s;
}

double at (VectorEnvelope& v, const VectorSettings& s, double seconds)
{
    const double step = kTick / kFs;
    for (double t = 0; t < seconds - 1e-9; t += step) v.advance (s, step);
    return v.value().padX / 0.1;                        // em numero de pontos
}
}

TEST_CASE ("Vetor: percorre os pontos, segura no de sustentacao e segue ao soltar", "[vetor]")
{
    auto s = fivePoints();
    VectorEnvelope v;
    v.start (s);
    REQUIRE (at (v, s, 0.05) == Approx (0.5).margin (0.01));
    REQUIRE (at (v, s, 0.2) == Approx (2.5).margin (0.02));
    REQUIRE (at (v, s, 1.0) == Approx (3.0).margin (1e-5));
    REQUIRE (v.holding());
    v.release();
    REQUIRE (at (v, s, 0.05) == Approx (3.5).margin (0.02));
    REQUIRE (at (v, s, 0.2) == Approx (4.0).margin (1e-5));
    REQUIRE (v.finished());

    // "Normal": solta antes da sustentacao e parte de onde estava para o ponto seguinte ao de sustentacao
    v.start (s);
    at (v, s, 0.1);
    v.release();
    REQUIRE (at (v, s, 0.05) == Approx (2.5).margin (0.03));       // no meio do caminho entre o ponto 1 e o 4
    REQUIRE (at (v, s, 0.06) == Approx (4.0).margin (1e-5));

    // "Finish": toca todos os pontos com a duracao completa, com ou sem a tecla
    s.finish = true;
    v.start (s);
    at (v, s, 0.05);
    v.release();
    REQUIRE (at (v, s, 0.1) == Approx (1.5).margin (0.02));
    REQUIRE (at (v, s, 0.3) == Approx (4.0).margin (1e-5));
}

TEST_CASE ("Vetor: loops para a frente, para tras e alternado, com contagem", "[vetor]")
{
    auto s = fivePoints();
    s.loopMode = VectorLoop::Forward;
    VectorEnvelope v;
    v.start (s);
    at (v, s, 0.3);
    REQUIRE (at (v, s, 0.05) == Approx (1.5).margin (0.03));       // saltou do ponto 3 para o 1
    REQUIRE (at (v, s, 0.10) == Approx (2.5).margin (0.03));
    REQUIRE (at (v, s, 0.10) == Approx (1.5).margin (0.03));

    s.loopMode = VectorLoop::Backward;
    v.start (s);
    at (v, s, 0.3);
    REQUIRE (at (v, s, 0.05) == Approx (2.5).margin (0.03));
    REQUIRE (at (v, s, 0.10) == Approx (1.5).margin (0.03));
    REQUIRE (at (v, s, 0.10) == Approx (2.5).margin (0.03));       // voltou ao ponto 3

    s.loopMode = VectorLoop::Alternate;
    v.start (s);
    at (v, s, 0.3);
    REQUIRE (at (v, s, 0.15) == Approx (1.5).margin (0.03));
    REQUIRE (at (v, s, 0.10) == Approx (1.5).margin (0.03));       // ja subindo de novo
    REQUIRE (at (v, s, 0.10) == Approx (2.5).margin (0.03));

    s.loopMode = VectorLoop::Forward;
    s.loopCount = 2;
    v.start (s);
    at (v, s, 0.3 + 2 * 0.2 + 0.05);
    REQUIRE (v.value().padX / 0.1 == Approx (3.5).margin (0.05));  // duas repeticoes e depois segue adiante
}

TEST_CASE ("Vetor: Loop Rate, Time Scaling e Loop Smooth", "[vetor]")
{
    auto s = fivePoints();
    s.loopMode = VectorLoop::Forward;
    s.loopSeconds = 1.0;                       // uma passagem (do ponto 1 ao 3) em um segundo
    VectorEnvelope v;
    v.start (s);
    REQUIRE (at (v, s, 0.05) == Approx (0.5).margin (0.02));       // antes do loop valem os tempos dos pontos
    REQUIRE (at (v, s, 0.55) == Approx (2.0).margin (0.02));       // a primeira passagem ja segue o Loop Rate
    REQUIRE (at (v, s, 1.00) == Approx (2.0).margin (0.02));       // um ciclo depois, no mesmo lugar

    s = fivePoints();
    s.timeScale = 10.0;
    v.start (s);
    REQUIRE (at (v, s, 0.5) == Approx (0.5).margin (0.01));

    s = fivePoints();
    s.loopMode = VectorLoop::Forward;
    s.smoothSeconds = 0.05;
    v.start (s);
    at (v, s, 0.3);
    double biggest = 0, previous = v.value().padX;
    for (int i = 0; i < 1200; ++i) { v.advance (s, kTick / kFs); biggest = std::max (biggest, std::fabs (v.value().padX - previous)); previous = v.value().padX; }
    REQUIRE (biggest < 0.01);                  // sem o salto de 0,2

    // com Loop Rate, os trechos e o Loop Smooth dividem o ciclo (painel de referencia: 40,7% + 59,3%)
    s.loop = 2; s.loopSeconds = 1.0;
    s.seconds[3] = 0.407; s.smoothSeconds = 0.593;
    v.start (s);
    at (v, s, 0.2 + 0.407);
    REQUIRE (at (v, s, 0.593 / 2) == Approx (2.5).margin (0.02));       // voltando do ponto 3 para o 2
    REQUIRE (at (v, s, 0.593 / 2 + 0.407 / 2) == Approx (2.5).margin (0.02));
    REQUIRE (at (v, s, 1.0) == Approx (2.5).margin (0.02));             // um ciclo depois, no mesmo lugar
}

TEST_CASE ("Vetor: curvas entre pontos", "[vetor]")
{
    REQUIRE (VectorEnvelope::shape (0.5f, 10) == 0.5f);
    REQUIRE (VectorEnvelope::shape (0.5f, 0) == 0.0f);             // hold+step
    REQUIRE (VectorEnvelope::shape (0.5f, 20) == 1.0f);            // step+hold
    for (int c = 0; c <= 20; ++c)
    {
        REQUIRE (VectorEnvelope::shape (1.0f, c) == 1.0f);
        if (c > 0 && c < 20) REQUIRE (VectorEnvelope::shape (0.0f, c) == 0.0f);
        if (c > 0) REQUIRE (VectorEnvelope::shape (0.5f, c) >= VectorEnvelope::shape (0.5f, c - 1));
    }
}

TEST_CASE ("Vetor no audio: a mistura caminha do oscilador 1 para o 3 e o quadrado move a afinacao", "[vetor]")
{
    auto p = plainPatch();
    p[P::Osc1Wave] = 5; p[P::Osc2On] = 0;
    p[P::Osc3Wave] = 0; p[P::Osc3Coarse] = 16;
    p[P::point (1, P::PtTime)] = 800;
    p[P::point (0, P::PtMixY)] = 1; p[P::point (1, P::PtMixY)] = 0; p[P::point (2, P::PtMixY)] = 0;
    p[P::point (1, P::PtPadX)] = 1; p[P::point (2, P::PtPadX)] = 1;
    p[P::VecMode] = (float) (int) VectorMode::Mix;
    auto levels = [&] (const Audio& a, size_t from)
    { return std::pair { toneAmplitude (a.left, kFs, noteToHz (57), from, 4800), toneAmplitude (a.left, kFs, noteToHz (73), from, 4800) }; };
    auto a = playNote (p, 57, 1.0);
    auto [one, three] = levels (a, 0);
    REQUIRE (one > 5 * three);
    std::tie (one, three) = levels (a, 38400);
    REQUIRE (three > 100 * one);

    p[P::VecMode] = (float) (int) VectorMode::Off;            // desligado: vale so o ponto 1
    a = playNote (p, 57, 1.0);
    std::tie (one, three) = levels (a, 38400);
    REQUIRE (one > 100 * three);

    // alvo do eixo X = afinacao, modo XY
    auto q = sinePatch();
    q[P::VecMode] = (float) (int) VectorMode::XY;
    q[P::VecXTarget] = (float) (int) Target::Pitch123; q[P::VecXInt] = 0.76f;
    q[P::point (1, P::PtTime)] = 20;
    q[P::point (1, P::PtPadX)] = 1;
    REQUIRE (pitchOf (q, 72) == Approx (1200).margin (0.2));

    // Solo Point congela no ponto selecionado
    q[P::VecSolo] = 1; q[P::VecSelected] = 1;
    REQUIRE (pitchOf (q, 60) == Approx (0).margin (0.2));
}
