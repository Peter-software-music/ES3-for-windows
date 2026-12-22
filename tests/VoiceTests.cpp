// Parte 2: vozes, modos de teclado e MIDI.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "TestTools.h"

using namespace es3;
using namespace es3::test;
using Catch::Approx;

namespace
{
int playing (const Engine& e)
{
    int n = 0;
    for (int i = 0; i < Engine::kPhysicalVoices; ++i) n += e.voice (i).active() && ! e.voice (i).dying() ? 1 : 0;
    return n;
}

int held (const Engine& e)
{
    int n = 0;
    for (int i = 0; i < Engine::kPhysicalVoices; ++i) n += e.voice (i).active() && ! e.voice (i).dying() && ! e.voice (i).released() ? 1 : 0;
    return n;
}

int soundingNote (const Engine& e)
{
    for (int i = 0; i < Engine::kPhysicalVoices; ++i)
        if (e.voice (i).active() && ! e.voice (i).dying() && ! e.voice (i).released()) return e.voice (i).note();
    return -1;
}

Patch sinePatch()
{
    auto p = plainPatch();
    p[P::Osc1Wave] = 5;
    return p;
}
}

TEST_CASE ("Afinacao: todas as notas batem com o temperamento igual", "[vozes][afinacao]")
{
    for (double fs : { 44100.0, 48000.0, 96000.0 })
        for (int note : { 24, 45, 60, 69, 84, 108 })
        {
            const auto a = playNote (sinePatch(), note, 0.75, fs);
            const double expected = noteToHz (note);
            INFO ("nota " << note << " a " << fs << " Hz");
            REQUIRE (std::fabs (cents (measureFrequency (a.left, fs, expected), expected)) < 0.02);
        }
}

TEST_CASE ("Tune, Transpose, semitons e cents deslocam a afinacao", "[vozes][afinacao]")
{
    auto measure = [] (const Patch& p, double expectedNote)
    {
        const auto a = playNote (p, 60, 0.75);
        return cents (measureFrequency (a.left, a.fs, noteToHz (expectedNote)), noteToHz (expectedNote));
    };
    auto p = sinePatch();
    p[P::Tune] = 35;          REQUIRE (std::fabs (measure (p, 60.35)) < 0.02);
    p[P::Tune] = 0; p[P::Transpose] = -12; REQUIRE (std::fabs (measure (p, 48)) < 0.02);
    p[P::Transpose] = 0; p[P::Osc1Coarse] = 7; p[P::Osc1Fine] = -20; REQUIRE (std::fabs (measure (p, 66.8)) < 0.02);
}

TEST_CASE ("CBD mantem os batimentos parecidos ao longo do teclado", "[vozes][afinacao]")
{
    auto p = sinePatch();
    p[P::Osc1Fine] = 10;
    p[P::Cbd] = 4;            // 100%
    for (int note : { 36, 60, 84 })
    {
        const auto a = playNote (p, note, 0.9);
        const double base = noteToHz (note), hz = measureFrequency (a.left, a.fs, base);
        // diferenca em Hz igual a de C3 (nota 60), a referencia
        REQUIRE (hz - base == Approx (noteToHz (60.1) - noteToHz (60)).epsilon (0.02));
    }
}

TEST_CASE ("Pitch bend respeita as faixas para cima e para baixo", "[vozes][midi]")
{
    auto p = sinePatch();
    p[P::BendUp] = 12;
    auto measure = [&] (float bend, double expected)
    {
        Session s (p);
        s.engine.pitchBend (bend);
        s.render (0.1);
        s.engine.noteOn (60, 1.0f);
        const auto a = s.render (0.75);
        return cents (measureFrequency (a.left, a.fs, noteToHz (expected)), noteToHz (expected));
    };
    p[P::BendDown] = -1;      // "link": igual a faixa para cima
    REQUIRE (std::fabs (measure (1.0f, 72)) < 0.05);
    REQUIRE (std::fabs (measure (-1.0f, 48)) < 0.05);
    REQUIRE (std::fabs (measure (0.5f, 66)) < 0.05);
    p[P::BendDown] = 5;
    REQUIRE (std::fabs (measure (-1.0f, 55)) < 0.05);
}

TEST_CASE ("Velocity controla o volume conforme a sensibilidade da ENV 3", "[vozes][midi]")
{
    auto p = sinePatch();
    p[P::Env3Vel] = 1;
    const double full = rms (playNote (p, 60, 0.5, 48000, 1.0f).left, 4800);
    const double half = rms (playNote (p, 60, 0.5, 48000, 0.5f).left, 4800);
    REQUIRE (half / full == Approx (0.5).epsilon (0.01));      // manual: 50% de velocity = metade do nivel
    p[P::Env3Vel] = 0;
    REQUIRE (rms (playNote (p, 60, 0.5, 48000, 0.1f).left, 4800) == Approx (full).epsilon (0.01));
}

TEST_CASE ("Polifonia respeita o limite e rouba vozes sem estalar", "[vozes][polifonia]")
{
    auto p = sinePatch();
    p[P::Voices] = 4;
    p[P::Env3AtkMin] = p[P::Env3AtkMax] = 10;
    p[P::Volume] = 0;
    Session s (p);
    std::vector<float> all;
    for (int n = 0; n < 12; ++n)
    {
        s.engine.noteOn (48 + n * 3, 1.0f);
        const auto a = s.render (0.05);
        all.insert (all.end(), a.left.begin(), a.left.end());
        REQUIRE (playing (s.engine) == std::min (n + 1, 4));
    }
    // as quatro notas mais recentes sobrevivem
    for (int n = 0; n < 8; ++n) s.engine.noteOff (48 + n * 3);
    REQUIRE (held (s.engine) == 4);

    // nenhum salto entre amostras maior do que as proprias senoides permitem
    double jump = 0;
    for (size_t i = 1; i < all.size(); ++i) jump = std::max (jump, (double) std::fabs (all[i] - all[i - 1]));
    REQUIRE (jump < 0.09);
}

TEST_CASE ("Notas soltas liberam suas vozes", "[vozes][polifonia]")
{
    Session s (sinePatch());
    for (int n = 0; n < 6; ++n) s.engine.noteOn (50 + n, 0.8f);
    s.render (0.05);
    REQUIRE (playing (s.engine) == 6);
    for (int n = 0; n < 6; ++n) s.engine.noteOff (50 + n);
    s.render (0.1);
    REQUIRE (playing (s.engine) == 0);
    REQUIRE (peak (s.render (0.1).left) == 0.0);
}

TEST_CASE ("Pedal de sustain segura as notas ate ser solto", "[vozes][midi]")
{
    for (int mode : { 0, 1, 2 })
    {
        auto p = sinePatch();
        p[P::KeyMode] = (float) mode;
        Session s (p);
        s.engine.controller (64, 127);
        s.engine.noteOn (60, 1.0f);
        s.render (0.05);
        s.engine.noteOff (60);
        s.render (0.2);
        INFO ("modo " << mode);
        REQUIRE (held (s.engine) == 1);
        s.engine.noteOn (64, 1.0f);       // tocada com o pedal e ainda presa quando ele sobe
        s.render (0.05);
        s.engine.controller (64, 0);
        s.render (0.05);
        REQUIRE (held (s.engine) == 1);
        REQUIRE (soundingNote (s.engine) == 64);
        s.engine.noteOff (64);
        s.render (0.1);
        REQUIRE (playing (s.engine) == 0);
    }
}

TEST_CASE ("Modo Mono: uma voz, prioridade da ultima nota e retorno a tecla presa", "[vozes][mono]")
{
    auto p = sinePatch();
    p[P::KeyMode] = (float) (int) KeyMode::Mono;
    Session s (p);
    s.engine.noteOn (60, 1.0f); s.render (0.05);
    s.engine.noteOn (67, 1.0f); s.render (0.05);
    REQUIRE (playing (s.engine) == 1);
    REQUIRE (soundingNote (s.engine) == 67);
    s.engine.noteOff (67); s.render (0.05);
    REQUIRE (soundingNote (s.engine) == 60);
    s.engine.noteOff (60); s.render (0.05);
    REQUIRE (playing (s.engine) == 0);
}

TEST_CASE ("Mono dispara os envelopes a cada nota; Legato nao", "[vozes][legato]")
{
    for (auto mode : { KeyMode::Mono, KeyMode::Legato })
    {
        auto p = sinePatch();
        p[P::KeyMode] = (float) (int) mode;
        p[P::Env3Dec] = 150; p[P::Env3Sus] = 0.1f;
        Session s (p);
        s.engine.noteOn (60, 1.0f);
        s.render (0.4);
        s.engine.noteOn (64, 1.0f);       // sobreposta
        const double after = peak (s.render (0.05).left);
        INFO ((mode == KeyMode::Mono ? "Mono" : "Legato"));
        if (mode == KeyMode::Mono) REQUIRE (after > 0.2);
        else REQUIRE (after < 0.05);

        // nota separada: os dois disparam
        s.engine.noteOff (60); s.engine.noteOff (64);
        s.render (0.1);
        s.engine.noteOn (62, 1.0f);
        REQUIRE (peak (s.render (0.05).left) > 0.2);
    }
}

TEST_CASE ("Glide leva o tempo ajustado e chega na nota", "[vozes][glide]")
{
    auto p = sinePatch();
    p[P::KeyMode] = (float) (int) KeyMode::Mono;
    p[P::Glide] = 200;
    Session s (p);
    s.engine.noteOn (48, 1.0f); s.render (0.3);
    s.engine.noteOn (60, 1.0f);
    s.render (0.1);
    REQUIRE (s.engine.voice (0).pitch() == Approx (54).margin (0.1));      // metade do caminho
    s.render (0.11);
    REQUIRE (s.engine.voice (0).pitch() == Approx (60).margin (1e-6));

    // em Legato so ha glide quando as notas se sobrepoem
    p[P::KeyMode] = (float) (int) KeyMode::Legato;
    Session t (p);
    t.engine.noteOn (48, 1.0f); t.render (0.05); t.engine.noteOff (48); t.render (0.1);
    t.engine.noteOn (60, 1.0f); t.render (0.01);
    REQUIRE (t.engine.voice (0).pitch() == Approx (60));
    t.engine.noteOn (72, 1.0f); t.render (0.1);
    REQUIRE (t.engine.voice (0).pitch() == Approx (66).margin (0.1));
}

TEST_CASE ("Unison empilha vozes desafinadas e espalhadas no estereo", "[vozes][unison]")
{
    auto p = sinePatch();
    p[P::Unison] = 1; p[P::Analog] = 0.4f; p[P::Voices] = 8;
    Session poly (p);
    poly.engine.noteOn (60, 1.0f); poly.render (0.05);
    REQUIRE (playing (poly.engine) == 2);           // manual: em Poly, duas vozes por nota
    for (int n = 1; n < 8; ++n) { poly.engine.noteOn (60 + n, 1.0f); poly.render (0.02); }
    REQUIRE (playing (poly.engine) == 8);

    p[P::KeyMode] = (float) (int) KeyMode::Mono;
    Session mono (p);
    mono.engine.noteOn (60, 1.0f);
    const auto a = mono.render (0.5);
    REQUIRE (playing (mono.engine) == 8);           // em Mono, todas as vozes na mesma nota
    double difference = 0;
    for (size_t i = 0; i < a.size(); ++i) difference = std::max (difference, (double) std::fabs (a.left[i] - a.right[i]));
    REQUIRE (difference > 0.05);

    // o leque e simetrico: o centro continua afinado e o som se equilibra entre os canais
    REQUIRE (rms (a.left, 4800) / rms (a.right, 4800) == Approx (1.0).epsilon (0.35));
}

TEST_CASE ("Mod wheel aciona o vibrato montado por padrao no Router", "[vozes][midi][modulacao]")
{
    auto spread = [] (int wheel)
    {
        Session s (sinePatch());
        s.engine.controller (1, wheel);
        s.render (0.1);
        s.engine.noteOn (69, 1.0f);
        const auto a = s.render (0.5);
        double lo = 1e9, hi = 0;
        for (size_t from = 2400; from + 2048 + 512 < a.size(); from += 256)
        {
            const double f = measureFrequency (a.left, a.fs, 440.0, from, 1024, 128);
            lo = std::min (lo, f); hi = std::max (hi, f);
        }
        return cents (hi, lo);
    };
    REQUIRE (spread (0) < 1.0);
    REQUIRE (spread (127) > 25.0);
}

TEST_CASE ("O resultado nao depende do tamanho do bloco do host", "[vozes][estabilidade]")
{
    struct Event { int at, note; bool on; };
    const Event events[] = { { 37, 48, true }, { 1003, 55, true }, { 2501, 48, false }, { 2502, 60, true }, { 6007, 55, false }, { 9000, 60, false } };
    auto run = [&] (int block)
    {
        Patch p;                       // patch completo: filtros, envelopes, ruido, LFO
        p[P::Osc3Wave] = 1; p[P::point (0, P::PtMixX)] = 0.7f; p[P::point (0, P::PtMixY)] = 0.5f;
        p[P::Flt2Cut] = 0.5f; p[P::Flt2Fm] = 0.2f; p[P::FltDrive] = 0.3f;
        p[P::router (4, P::RTarget)] = (float) (int) Target::Cut12;
        p[P::router (4, P::RSource)] = (float) (int) Source::Lfo2;
        p[P::router (4, P::RInt)] = 0.3f;
        Session s (p, 44100.0);
        std::vector<float> l (12000), r (12000);
        size_t next = 0;
        for (int pos = 0; pos < 12000;)
        {
            int end = std::min (12000, (pos / block + 1) * block);
            while (next < std::size (events) && events[next].at == pos)
            {
                if (events[next].on) s.engine.noteOn (events[next].note, 0.9f); else s.engine.noteOff (events[next].note);
                ++next;
            }
            if (next < std::size (events)) end = std::min (end, events[next].at);
            s.engine.render (l.data() + pos, r.data() + pos, end - pos);
            pos = end;
        }
        return l;
    };
    const auto reference = run (512);
    REQUIRE (peak (reference) > 0.05);
    for (int block : { 1, 7, 64, 333, 4096 })
    {
        INFO ("bloco " << block);
        REQUIRE (run (block) == reference);       // identico, bit a bit
    }
}

TEST_CASE ("A nota comeca exatamente na amostra do evento", "[vozes][midi]")
{
    auto p = plainPatch();
    p[P::OscStart] = (float) (int) OscStart::Hard;
    for (int offset : { 0, 5, 16, 100, 1001 })
    {
        Session s (p);
        std::vector<float> l (2048), r (2048);
        s.engine.render (l.data(), r.data(), offset);
        s.engine.noteOn (69, 1.0f);
        s.engine.render (l.data() + offset, r.data() + offset, 2048 - offset);
        int first = 0;
        while (first < 2048 && std::fabs (l[(size_t) first]) < 1e-6f) ++first;
        INFO ("evento em " << offset << ", som em " << first);
        REQUIRE (first >= offset);
        REQUIRE (first <= offset + 6);           // 4 amostras de atraso fixo dos osciladores
    }
}

TEST_CASE ("All notes off e all sound off", "[vozes][midi]")
{
    auto p = sinePatch();
    p[P::Env3Rel] = 2000;
    Session s (p);
    for (int n = 0; n < 5; ++n) s.engine.noteOn (50 + n, 1.0f);
    s.render (0.05);
    s.engine.controller (123, 0);
    s.render (0.05);
    REQUIRE (held (s.engine) == 0);
    REQUIRE (playing (s.engine) == 5);           // ainda no release
    s.engine.controller (120, 0);
    s.render (0.02);
    REQUIRE (peak (s.render (0.05).left) == 0.0);
}
