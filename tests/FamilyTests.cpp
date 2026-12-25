// Presets que viram RX1, RXM, RXP, RXE e RFM2. Os arquivos sao montados aqui; os valores iniciais de cada sintetizador vieram
// de projetos abertos que leram o Logic 12.4 (docs/PRESETS.md), e os tamanhos dos arquivos antigos, do Logic de 2007.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "PstBuilder.h"
#include "TestTools.h"
#include "params/Language.h"
#include "presets/Family.h"

using namespace es3;
using namespace es3::test;

namespace
{
const Synth kFamily[] { Synth::Rx1, Synth::RxM, Synth::RxP, Synth::RxE, Synth::Rfm2 };

std::vector<float> initial (Synth s)
{
    switch (s)
    {
        case Synth::Rx1: return { 0, 0, 0, 47, 34, 0, 0, 15.079f, 37.008f, 4.04f, 0.797f, 37.795f, 645, 37.7f, 0, 3.175f, 50.794f, 1, 1, 3, 2, 50, 1, 22.047f, 61.417f, 6, 0, 0, 2.362f, 25.197f, 30, 2, -3, 15, 0, 7.01f, -1, 0, 0, 0 };
        case Synth::RxM: return { 0, 22.6f, 1, 0, 34.646f, 50.394f, 2400, 27, 65, 6050, 9, 0, 0, 12, -1, 0 };
        case Synth::RxP: return { 0, 2, 0, 0, 28, 32, 100, 0, 22.047f, 33.071f, 100, 76, 100, 0, 1, 0, 568, 0, 40.3f, 36, 0, 0, 0.02f, 0, 12, -1, 0 };
        case Synth::RxE: return { 0, 1, 1, 35.433f, 6.299f, 24, 53, 10, 240, 1280, 1, -0.8f, 1, 6, 12, -1, 0 };
        default:
        {
            std::vector<float> v (70, 0.0f);
            for (const auto& [i, x] : std::initializer_list<std::pair<int, float>> { { 2, 16.0f }, { 4, -12.0f }, { 6, 2.5f }, { 7, 0.64f }, { 13, 0.113f }, { 19, 1.0f }, { 30, 0.033f }, { 32, 240.0f }, { 33, 0.246f },
                                                                                 { 34, 58.0f }, { 35, 0.63f }, { 41, 0.48f }, { 43, 500.0f }, { 44, 0.427f }, { 45, 72.0f }, { 49, 0.26f }, { 58, 7.0f }, { 63, 1.0f }, { 64, 0.28f }, { 65, -1.0f }, { 66, 0.2f }, { 69, 2.0f } }) v[(size_t) i] = x;
            return v;
        }
    }
}

PstFile file (Synth s, std::vector<float> values, PstBuilder::Format format = PstBuilder::Format::Little)
{
    PstBuilder b ((int) values.size());
    b.values = std::move (values);
    b.pluginId = synthInfo (s).plugin;
    const auto bytes = b.build (format);
    PstFile f;
    std::string error;
    REQUIRE (readPst (bytes.data(), bytes.size(), f, error));
    return f;
}

Preset converted (Synth s, std::vector<float> values)
{
    Es2Import out;
    std::string error;
    REQUIRE (convertPst (file (s, std::move (values)), "Teste", out, error));
    return out.preset;
}

void change (Patch& p, Synth s, const char* control, float v)
{
    const auto* c = familyControl (s, control);
    INFO (control);
    REQUIRE (c != nullptr);
    c->set (p, v);
}
}

TEST_CASE ("Familia: cada controle le de volta o que gravou, em qualquer ordem", "[familia]")
{
    for (const auto s : kFamily)
    {
        const auto& all = familyControls (s);
        REQUIRE (all.size() > 10);
        Random rng (7);
        for (int round = 0; round < 40; ++round)
        {
            auto p = familyStart (s);
            std::vector<float> wanted;
            for (const auto& c : all) wanted.push_back (c.valueAt (rng.uni()));
            // de tras para a frente nas voltas impares: um controle nao pode estragar outro
            for (int pass = 0; pass < 2; ++pass)
                for (size_t k = 0; k < all.size(); ++k) { const size_t i = round % 2 ? all.size() - 1 - k : k; all[i].set (p, wanted[i]); }
            for (size_t i = 0; i < all.size(); ++i)
            {
                const auto& c = all[i];
                const std::string name = c.name;
                if (name == "Unison") continue;                              // o Stereo Detune tambem o liga
                if (name == "Env to FM" && wanted[i] > 0.0f) continue;       // a soma com FM Intensity para em 1
                const float read = c.get (p);
                if (name == "Carrier Harmonic" && wanted[i] < 0.5f)          // meio harmonico mais 0,4 e o mesmo que um menos 0,1
                {
                    CHECK (std::max (0.5f, read) + all[i + 1].get (p) == Catch::Approx (0.5f + wanted[i + 1]).margin (0.002));
                    ++i;
                    continue;
                }
                INFO (synthInfo (s).name << " / " << name << ": gravado " << wanted[i] << ", lido " << read);
                if (c.reading == Reading::Decibels) CHECK (read == Catch::Approx (std::clamp (wanted[i], -60.0f, 6.0f)).margin (0.01));
                else CHECK (std::fabs (c.place (read) - c.place (wanted[i])) < 0.012f);
            }
        }
        for (const auto& c : all)
        {
            INFO (synthInfo (s).name << " / " << c.name);
            CHECK (c.place (c.min) == Catch::Approx (0.0f).margin (1e-4));
            CHECK (c.place (c.max) == Catch::Approx (1.0f).margin (1e-4));
            for (float x : { 0.0f, 0.2f, 0.5f, 0.8f, 1.0f }) { CHECK (c.place (c.valueAt (x)) == Catch::Approx (x).margin (c.isStepped() || c.reading == Reading::Number || c.reading == Reading::Pulse || c.reading == Reading::Rate ? 0.51 : 1e-3)); CHECK_FALSE (c.text (c.valueAt (x)).empty()); }
            CHECK (c.start >= c.min);
            CHECK (c.start <= c.max);
        }
    }
}

TEST_CASE ("Familia: arquivos .pst dos cinco sintetizadores sao convertidos e tocam", "[familia]")
{
    for (const auto s : kFamily)
        for (const auto format : { PstBuilder::Format::Little, PstBuilder::Format::Big, PstBuilder::Format::Oldest })
        {
            INFO (synthInfo (s).name);
            const auto f = file (s, initial (s), format);
            Es2Import out;
            std::string error;
            REQUIRE (convertPst (f, "Teste", out, error));
            CHECK (out.preset.origin == synthInfo (s).key);
            CHECK (synthFromKey (out.preset.origin) == s);
            CHECK (out.preset.comment.find (std::to_string (familyLikeness (s)) + "%") != std::string::npos);
            for (const auto& c : familyControls (s))
                if (const float v = initial (s)[(size_t) c.position]; c.reading != Reading::Decibels) { INFO (c.name); CHECK (std::fabs (c.place (c.get (out.preset.patch)) - c.place (v)) < 0.012f); }
            for (int i = 0; i < kNumParams; ++i) CHECK (out.preset.patch[i] == constrain (spec (i), out.preset.patch[i]));

            const auto a = playNote (out.preset.patch, 48, 0.6);
            CHECK (allFinite (a.left));
            CHECK (rms (a.left) > 0.003);
            CHECK (peak (a.left) < 2.0);

            // vai e volta no formato do ES3
            const auto again = readPresets (writePreset (out.preset), error);
            REQUIRE (again.size() == 1);
            CHECK (again[0].origin == out.preset.origin);
            CHECK (again[0].patch.v == out.preset.patch.v);
            CHECK (describePst (f, "x.pst").find (familyControls (s).back().name) != std::string::npos);
        }
    for (const auto s : kFamily) { CHECK (familyLikeness (s) > 60); CHECK (familyLikeness (s) < 95); }
}

// Cada versao do Logic acrescenta valores no fim. Um arquivo antigo e valido: o que ele nao traz fica no valor inicial.
TEST_CASE ("Familia: arquivos de versoes antigas do Logic abrem, com menos valores", "[familia]")
{
    const std::pair<Synth, std::vector<size_t>> sizes[] {
        { Synth::Rx1, { 36, 37 } }, { Synth::RxM, { 13, 15 } }, { Synth::RxP, { 24, 26 } }, { Synth::RxE, { 14, 16 } }, { Synth::Rfm2, { 60, 67 } } };
    for (const auto& [s, counts] : sizes)
        for (const auto count : counts)
        {
            auto v = initial (s);
            REQUIRE (v.size() > count);
            v.resize (count);
            INFO (synthInfo (s).name << " com " << count << " valores");
            const auto p = converted (s, v);
            CHECK (p.origin == synthInfo (s).key);
            for (const auto& c : familyControls (s))
            {
                if (c.reading == Reading::Decibels) continue;
                INFO (c.name);
                const float wanted = (size_t) c.position < count ? v[(size_t) c.position] : c.start;
                CHECK (std::fabs (c.place (c.get (p.patch)) - c.place (wanted)) < 0.012f);
            }
            CHECK (rms (playNote (p.patch, 48, 0.6).left) > 0.003);
        }
}

TEST_CASE ("Familia: arquivos vazios, estranhos ou de outros instrumentos nao derrubam nada", "[familia]")
{
    Es2Import out;
    std::string error;
    for (size_t count : { 0u, 1u })
    {
        CHECK_FALSE (convertPst (file (Synth::RxM, std::vector<float> (count, 1.0f)), "x", out, error));
        CHECK (error.find ("RXM") != std::string::npos);
    }
    PstFile other;
    other.pluginId = 213;
    other.values.resize (200);
    CHECK_FALSE (convertPst (other, "x", out, error));
    CHECK (error.find ("213") != std::string::npos);

    Random rng (3);
    for (const auto s : kFamily)
        for (int i = 0; i < 60; ++i)
        {
            std::vector<float> v (initial (s).size());
            for (auto& x : v) x = i == 0 ? std::numeric_limits<float>::quiet_NaN() : (i == 1 ? std::numeric_limits<float>::infinity() : (i == 2 ? -1.0e30f : 20000.0f * rng.bi() * rng.uni() * rng.uni()));
            const auto p = converted (s, v);
            for (int k = 0; k < kNumParams; ++k) REQUIRE (p.patch[k] == constrain (spec (k), p.patch[k]));
            if (i < 12) CHECK (allFinite (playNote (p.patch, 60, 0.1).left));
        }
}

// A 1.5.4 usava outros nomes. Eles sairam do programa, mas os sons guardados por ela continuam abrindo com o painel certo.
TEST_CASE ("Familia: a origem gravada pela versao 1.5.4 ainda e reconhecida", "[familia]")
{
    for (const auto s : kFamily)
    {
        std::string before = synthInfo (s).key;
        if (s == Synth::Rfm2) { before[0] = 'e'; before[3] = '1'; } else before.replace (0, 2, "es");
        INFO (synthInfo (s).name);
        CHECK (synthFromKey (before) == s);
        CHECK (synthFromKey (synthInfo (s).key) == s);
    }
    for (const char* other : { "", "es2x", "rx", "rx2", "rfm1", "RX1", "qualquer" }) CHECK (synthFromKey (other) == Synth::Es3);
    CHECK (synthFromKey ("es2") == Synth::Es2);
}

// O que so os arquivos de verdade mostraram: cada numero abaixo aparece em presets do Logic.
TEST_CASE ("Familia: opcoes dos arquivos lidas como no Logic", "[familia]")
{
    auto with = [] (Synth s, int position, float value) { auto v = initial (s); v[(size_t) position] = value; return converted (s, v).patch; };
    SECTION ("RX1: 16 vozes, uma voz ou Legato")
    {
        for (int n = 1; n < 16; ++n) { const auto p = with (Synth::Rx1, 33, (float) n); CHECK (p.i (P::KeyMode) == (int) KeyMode::Poly); CHECK (p.i (P::Voices) == n + 1); }
        CHECK (with (Synth::Rx1, 33, 0).i (P::KeyMode) == (int) KeyMode::Mono);
        CHECK (with (Synth::Rx1, 33, 16).i (P::KeyMode) == (int) KeyMode::Legato);
        CHECK (familyControl (Synth::Rx1, "Voices")->text (16) == "Legato");
    }
    SECTION ("RX1: sub-oscilador desligado, ruido e som de fora")
    {
        const auto* sub = familyControl (Synth::Rx1, "Sub");
        for (float off : { 5.0f, 7.0f })
        {
            auto v = initial (Synth::Rx1);
            v[18] = off; v[3] = 100; v[8] = 20;                      // so o sub, sem ressonancia que toque sozinha
            const auto p = converted (Synth::Rx1, v).patch;
            CHECK_FALSE (p.on (P::Osc3On));
            CHECK (sub->get (p) == off);
            CHECK (rms (playNote (p, 60, 1.0).left, 24000) < 1.0e-4);
        }
        const auto noise = with (Synth::Rx1, 18, 6);
        CHECK (noise.on (P::Osc3On));
        CHECK (noise[P::Osc3Wave] == 1.0f);
        CHECK (sub->text (6) == "Noise");
    }
    SECTION ("RX1: um bumbo feito so com a ressonancia soa desde o comeco")
    {
        auto v = initial (Synth::Rx1);
        v[3] = 100; v[18] = 5; v[8] = 100; v[11] = 0; v[21] = 100; v[15] = v[16] = 38.0f; v[12] = 260; v[13] = 1; v[23] = v[24] = 100;
        CHECK (toDb (rms (playNote (converted (Synth::Rx1, v).patch, 48, 0.3).left, 0, 9600)) > -36);
    }
    SECTION ("RX1: no meio do curso, o envelope de modulacao fica parado no valor cheio")
    {
        auto v = initial (Synth::Rx1);
        v[3] = 0; v[17] = 2; v[25] = 0; v[6] = v[7] = 40; v[28] = v[29] = 0; v[30] = 0; v[5] = 0; v[19] = 2;
        auto p = converted (Synth::Rx1, v).patch;
        p[P::FltOn] = 0;
        const auto a = playNote (p, 57, 2.0);
        const double wanted = noteToHz (57) * std::exp2 (pitchModCents (0.4f) / 1200.0);
        CHECK (cents (measureFrequency (a.left, 48000, wanted, 9600), wanted) == Catch::Approx (0).margin (2.0));
        CHECK (cents (measureFrequency (a.left, 48000, wanted, 62000), wanted) == Catch::Approx (0).margin (2.0));
        CHECK (familyControl (Synth::Rx1, "Mod Env Time")->text (0) == "Full");
    }
    SECTION ("RX1: o LFO no maximo sobe e desce uma oitava, e mudar o destino conserva a intensidade")
    {
        auto v = initial (Synth::Rx1);
        v[26] = 0; v[28] = v[29] = 100;
        auto p = converted (Synth::Rx1, v).patch;
        CHECK (pitchModCents (p[P::router (0, P::RInt)]) == Catch::Approx (1200).margin (5));
        const auto *dest = familyControl (Synth::Rx1, "LFO Dest"), *low = familyControl (Synth::Rx1, "LFO Wheel Min"), *high = familyControl (Synth::Rx1, "LFO Wheel Max");
        for (float d : { 3.0f, 0.0f, 5.0f, 0.0f }) { dest->set (p, d); CHECK (low->get (p) == Catch::Approx (100).margin (0.01)); CHECK (high->get (p) == Catch::Approx (100).margin (0.01)); }
    }
    SECTION ("RXE: a largura do pulso anda meio ponto por passo, ate 0,5%")
    {
        const auto* wave = familyControl (Synth::RxE, "Wave");
        CHECK (wave->text (1) == "Sawtooth");
        CHECK (wave->text (2) == "Pulse 50.0 %");
        CHECK (wave->text (97) == "Pulse 2.5 %");
        CHECK (wave->get (with (Synth::RxE, 2, 97)) == 97.0f);
        const auto thin = playNote (with (Synth::RxE, 2, 97), 57, 1.0), square = playNote (with (Synth::RxE, 2, 2), 57, 1.0);
        CHECK (rms (thin.left, 24000) < 0.6 * rms (square.left, 24000));
    }
    SECTION ("RFM2: Mod Wheel, pressao da tecla ou outro controlador")
    {
        const std::pair<float, Source> cases[] { { -1.0f, Source::Off }, { 1.0f, Source::ModWhl }, { 128.0f, Source::Touch }, { 11.0f, Source::CtrlE } };
        for (const auto& [value, source] : cases)
        {
            const auto p = with (Synth::Rfm2, 63, value);
            INFO (value);
            CHECK (p.i (P::router (3, P::RSource)) == (int) source);
            CHECK (familyControl (Synth::Rfm2, "FM Controller")->get (p) == value);
        }
        CHECK (with (Synth::Rfm2, 63, 11).i (P::CtrlE) == 11);
        CHECK (with (Synth::Rfm2, 65, -1).i (P::router (4, P::RVia)) == (int) Source::Off);
        CHECK (with (Synth::Rfm2, 65, 1).i (P::router (4, P::RVia)) == (int) Source::ModWhl);
    }
    SECTION ("RFM2: com uma voz so, o Unison junta duas")
    {
        auto v = initial (Synth::Rfm2);
        v[2] = 0; v[3] = 1;
        Session s (converted (Synth::Rfm2, v).patch);
        s.engine.noteOn (57, 1.0f);
        s.render (0.1);
        CHECK (s.engine.activeVoices() == 2);
    }
}

TEST_CASE ("Familia: o que cada sintetizador tem de proprio aparece no som", "[familia]")
{
    const double fs = 48000.0;
    auto open = [] (Synth s)                                // sem filtro, efeitos, vibrato nem velocidade no caminho
    {
        auto p = familyStart (s);
        p[P::FltOn] = 0; p[P::ModFxIntensity] = 0; p[P::DistAmount] = 0; p[P::Analog] = 0; p[P::Transpose] = 0;
        for (int f : { P::RInt, P::RViaInt }) p[P::router (0, f)] = 0;
        return p;
    };
    auto tone = [&] (const Audio& a, double hz) { return toDb (toneAmplitude (a.left, fs, hz, 9600, 19200)); };
    const double f = noteToHz (69);

    SECTION ("RXM: a quadrada fica uma oitava abaixo da serra")
    {
        auto p = open (Synth::RxM);
        const auto saw = playNote (p, 69, 0.7);
        CHECK (tone (saw, f) > tone (saw, 0.5 * f) + 50);
        change (p, Synth::RxM, "Mix", 100);
        const auto square = playNote (p, 69, 0.7);
        CHECK (tone (square, 0.5 * f) > tone (square, f) + 40);
        CHECK (tone (square, 1.5 * f) == Catch::Approx (tone (square, 0.5 * f) - 9.54).margin (0.8));
    }
    SECTION ("RX1: a largura do pulso vai ate meio por cento, e o sub desce uma ou duas oitavas")
    {
        auto p = open (Synth::Rx1);
        change (p, Synth::Rx1, "Amp Vel Min", 100); change (p, Synth::Rx1, "Amp Vel Max", 100);
        change (p, Synth::Rx1, "Osc Mix", 0);
        change (p, Synth::Rx1, "Waveform", 2);
        const auto square = playNote (p, 69, 0.7);
        CHECK (tone (square, f) > tone (square, 2 * f) + 40);
        change (p, Synth::Rx1, "Waveform", 52);              // 25%
        const auto quarter = playNote (p, 69, 0.7);
        CHECK (tone (quarter, 2 * f) > tone (quarter, f) - 4);
        CHECK (tone (quarter, 4 * f) < tone (quarter, f) - 30);
        change (p, Synth::Rx1, "Osc Mix", 100);
        for (const auto& [sub, ratio] : { std::pair { 0.0f, 0.5 }, { 1.0f, 0.25 }, { 2.0f, 0.25 } })
        {
            change (p, Synth::Rx1, "Sub", sub);
            const auto a = playNote (p, 69, 0.7);
            CHECK (tone (a, ratio * f) > tone (a, 0.77 * f) + 40);
            CHECK (measureFrequency (a.left, fs, ratio * f) == Catch::Approx (ratio * f).margin (0.05));
        }
    }
    SECTION ("RX1: os tres modos do amplificador")
    {
        auto p = open (Synth::Rx1);
        change (p, Synth::Rx1, "Amp Vel Min", 100); change (p, Synth::Rx1, "Amp Vel Max", 100);
        change (p, Synth::Rx1, "Attack", 200); change (p, Synth::Rx1, "Decay", 60); change (p, Synth::Rx1, "Sustain", 0); change (p, Synth::Rx1, "Release", 5);
        auto level = [&] (float mode, size_t from) { change (p, Synth::Rx1, "Amp Mode", mode); return toDb (rms (playNote (p, 57, 0.8).left, from, 1200)); };
        CHECK (level (2, 480) > level (0, 480) + 12);        // GateR: sem ataque
        CHECK (level (0, 33600) > level (1, 33600) + 40);    // ADSR: a sustentacao em zero cala a nota
        CHECK (level (2, 33600) == Catch::Approx (level (0, 33600)).margin (1.0));
    }
    SECTION ("RX1: o volume vai do minimo ao maximo com a velocidade")
    {
        auto p = open (Synth::Rx1);
        change (p, Synth::Rx1, "Amp Mode", 2);
        change (p, Synth::Rx1, "Amp Vel Min", 25); change (p, Synth::Rx1, "Amp Vel Max", 100);
        const double loud = rms (playNote (p, 57, 0.4, fs, 1.0f).left, 9600), soft = rms (playNote (p, 57, 0.4, fs, 1.0f / 127.0f).left, 9600);
        CHECK (toDb (soft / loud) == Catch::Approx (toDb (0.25 + 0.75 / 127)).margin (0.3));
    }
    SECTION ("RXP: cinco ondas ao mesmo tempo, cada uma na sua oitava")
    {
        auto p = open (Synth::RxP);
        change (p, Synth::RxP, "Amp Mode", 0);
        const std::pair<const char*, double> parts[] { { "Triangle", 1 }, { "Sawtooth", 1 }, { "Square", 1 }, { "-1 Octave", 0.5 }, { "-2 Octaves", 0.25 } };
        for (const auto& [name, ratio] : parts)
        {
            for (const auto& other : parts) change (p, Synth::RxP, other.first, 0);
            change (p, Synth::RxP, name, 100);
            const auto a = playNote (p, 69, 0.7);
            INFO (name);
            CHECK (tone (a, ratio * f) > -40);
            CHECK (tone (a, ratio * f) > tone (a, 0.5 * ratio * f) + 40);
        }
        for (const auto& other : parts) change (p, Synth::RxP, other.first, 0);
        change (p, Synth::RxP, "Noise", 100);
        CHECK (toDb (rms (playNote (p, 69, 0.5).left)) > -45);
    }
    SECTION ("RXE: o LFO e vibrato na serra e largura no pulso")
    {
        auto p = open (Synth::RxE);
        change (p, Synth::RxE, "Vib/PWM", 40); change (p, Synth::RxE, "Speed", 5);
        CHECK (targetNames()[(size_t) p.i (P::router (0, P::RTarget))] == targetNames()[(size_t) Target::Pitch123]);
        change (p, Synth::RxE, "Wave", 2);
        CHECK (p.i (P::router (0, P::RTarget)) == (int) Target::Osc2Wave);
        CHECK (familyControl (Synth::RxE, "Vib/PWM")->get (p) == Catch::Approx (40).margin (0.1));
        change (p, Synth::RxE, "Attack", 0);
        const auto a = playNote (p, 69, 1.2);
        CHECK (measureFrequency (a.left, fs, f, 9600, 32768) == Catch::Approx (f).margin (1.0));        // a afinacao nao treme
    }
    SECTION ("RFM2: portadora, modulador e razoes ate 36")
    {
        auto p = open (Synth::Rfm2);
        for (const char* c : { "Env to FM", "FM Intensity", "Velocity" }) change (p, Synth::Rfm2, c, 0);
        change (p, Synth::Rfm2, "Vol Sustain", 1);
        const double low = noteToHz (45);
        for (const auto& [h, ratio] : { std::pair { 0.0f, 0.5 }, { 1.0f, 1.0 }, { 3.0f, 3.0 }, { 7.0f, 7.0 }, { 12.0f, 12.0 }, { 36.0f, 36.0 } })
        {
            change (p, Synth::Rfm2, "Carrier Harmonic", h);
            INFO (h);
            CHECK (cents (measureFrequency (playNote (p, 45, 0.7).left, fs, ratio * low), ratio * low) == Catch::Approx (0).margin (1.0));
        }
        change (p, Synth::Rfm2, "Carrier Harmonic", 5);
        change (p, Synth::Rfm2, "FM Intensity", 0.2f);
        const auto a = playNote (p, 57, 0.7);
        const double g = noteToHz (57);
        CHECK (tone (a, 6 * g) > -45);                       // bandas laterais a um harmonico da portadora
        CHECK (tone (a, 4 * g) > -45);
        CHECK (tone (a, 4.5 * g) < tone (a, 4 * g) - 30);
        change (p, Synth::Rfm2, "FM Intensity", 0);
        change (p, Synth::Rfm2, "Carrier Harmonic", 1);
        change (p, Synth::Rfm2, "Sub Osc Level", 1);
        const auto sub = playNote (p, 57, 0.7);
        CHECK (tone (sub, 0.5 * g) == Catch::Approx (tone (sub, g)).margin (1.5));
        change (p, Synth::Rfm2, "Sub Osc Level", 0);
        change (p, Synth::Rfm2, "Fixed Carrier", 1);
        const double first = measureFrequency (playNote (p, 48, 0.7).left, fs, noteToHz (60)), second = measureFrequency (playNote (p, 72, 0.7).left, fs, noteToHz (60));
        CHECK (std::fabs (cents (first, second)) < 3.0);
    }
}
