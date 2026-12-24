// Presets do ES1, ES M, ES P, ES E e EFM1. Os arquivos sao montados aqui; os valores iniciais de cada sintetizador vieram de
// projetos abertos que leram o Logic 12.4 (docs/PRESETS.md).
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
const Synth kFamily[] { Synth::Es1, Synth::EsM, Synth::EsP, Synth::EsE, Synth::Efm1 };

std::vector<float> initial (Synth s)
{
    switch (s)
    {
        case Synth::Es1: return { 0, 0, 0, 47, 34, 0, 0, 15.079f, 37.008f, 4.04f, 0.797f, 37.795f, 645, 37.7f, 0, 3.175f, 50.794f, 1, 1, 3, 2, 50, 1, 22.047f, 61.417f, 6, 0, 0, 2.362f, 25.197f, 30, 2, -3, 15, 0, 7.01f, -1, 0, 0, 0 };
        case Synth::EsM: return { 0, 22.6f, 1, 0, 34.646f, 50.394f, 2400, 27, 65, 6050, 9, 0, 0, 12, -1, 0 };
        case Synth::EsP: return { 0, 2, 0, 0, 28, 32, 100, 0, 22.047f, 33.071f, 100, 76, 100, 0, 1, 0, 568, 0, 40.3f, 36, 0, 0, 0.02f, 0, 12, -1, 0 };
        case Synth::EsE: return { 0, 1, 1, 35.433f, 6.299f, 24, 53, 10, 240, 1280, 1, -0.8f, 1, 6, 12, -1, 0 };
        default:
        {
            std::vector<float> v (70, 0.0f);
            for (const auto& [i, x] : std::initializer_list<std::pair<int, float>> { { 2, 16.0f }, { 4, -12.0f }, { 6, 2.5f }, { 7, 0.64f }, { 13, 0.113f }, { 19, 1.0f }, { 30, 0.033f }, { 32, 240.0f }, { 33, 0.246f },
                                                                                 { 34, 58.0f }, { 35, 0.63f }, { 41, 0.48f }, { 43, 500.0f }, { 44, 0.427f }, { 45, 72.0f }, { 49, 0.26f }, { 58, 7.0f }, { 69, 2.0f } }) v[(size_t) i] = x;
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

TEST_CASE ("Familia: arquivos incompletos, estranhos ou de outros instrumentos nao derrubam nada", "[familia]")
{
    Es2Import out;
    std::string error;
    CHECK_FALSE (convertPst (file (Synth::EsM, std::vector<float> (9, 1.0f)), "x", out, error));
    CHECK (error.find ("ES M") != std::string::npos);
    PstFile other;
    other.pluginId = 213;
    other.values.resize (200);
    CHECK_FALSE (convertPst (other, "x", out, error));
    CHECK (error.find ("213") != std::string::npos);

    Random rng (3);
    for (const auto s : kFamily)
        for (int i = 0; i < 60; ++i)
        {
            std::vector<float> v ((size_t) synthInfo (s).values);
            for (auto& x : v) x = i == 0 ? std::numeric_limits<float>::quiet_NaN() : (i == 1 ? std::numeric_limits<float>::infinity() : (i == 2 ? -1.0e30f : 20000.0f * rng.bi() * rng.uni() * rng.uni()));
            const auto p = converted (s, v);
            for (int k = 0; k < kNumParams; ++k) REQUIRE (p.patch[k] == constrain (spec (k), p.patch[k]));
            if (i < 12) CHECK (allFinite (playNote (p.patch, 60, 0.1).left));
        }
}

TEST_CASE ("Familia: nomes de pastas e arquivos dizem de qual sintetizador sao as ondas", "[familia]")
{
    const std::pair<const char*, Synth> names[] = {
        { "ES1", Synth::Es1 }, { "es1 waves", Synth::Es1 }, { "ES1_saw", Synth::Es1 }, { "ES M", Synth::EsM }, { "ESM", Synth::EsM }, { "es-m (Logic)", Synth::EsM }, { "ES Mono", Synth::EsM },
        { "ES P", Synth::EsP }, { "ESP square", Synth::EsP }, { "ES E", Synth::EsE }, { "ESE", Synth::EsE }, { "EFM1", Synth::Efm1 }, { "ES2 Digiwaves", Synth::Es2 },
        { "ESMERALDA", Synth::Count }, { "ES10", Synth::Count }, { "Especial", Synth::Count }, { "Ondas", Synth::Count }, { "", Synth::Count }, { "ES Pads", Synth::Count } };
    for (const auto& [name, synth] : names) { INFO (name); CHECK (synthFromName (name) == synth); }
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

    SECTION ("ES M: a quadrada fica uma oitava abaixo da serra")
    {
        auto p = open (Synth::EsM);
        const auto saw = playNote (p, 69, 0.7);
        CHECK (tone (saw, f) > tone (saw, 0.5 * f) + 50);
        change (p, Synth::EsM, "Mix", 100);
        const auto square = playNote (p, 69, 0.7);
        CHECK (tone (square, 0.5 * f) > tone (square, f) + 40);
        CHECK (tone (square, 1.5 * f) == Catch::Approx (tone (square, 0.5 * f) - 9.54).margin (0.8));
    }
    SECTION ("ES1: a largura do pulso vai ate meio por cento, e o sub desce uma ou duas oitavas")
    {
        auto p = open (Synth::Es1);
        change (p, Synth::Es1, "Amp Vel Min", 100); change (p, Synth::Es1, "Amp Vel Max", 100);
        change (p, Synth::Es1, "Osc Mix", 0);
        change (p, Synth::Es1, "Waveform", 2);
        const auto square = playNote (p, 69, 0.7);
        CHECK (tone (square, f) > tone (square, 2 * f) + 40);
        change (p, Synth::Es1, "Waveform", 52);              // 25%
        const auto quarter = playNote (p, 69, 0.7);
        CHECK (tone (quarter, 2 * f) > tone (quarter, f) - 4);
        CHECK (tone (quarter, 4 * f) < tone (quarter, f) - 30);
        change (p, Synth::Es1, "Osc Mix", 100);
        for (const auto& [sub, ratio] : { std::pair { 0.0f, 0.5 }, { 1.0f, 0.25 }, { 2.0f, 0.25 } })
        {
            change (p, Synth::Es1, "Sub", sub);
            const auto a = playNote (p, 69, 0.7);
            CHECK (tone (a, ratio * f) > tone (a, 0.77 * f) + 40);
            CHECK (measureFrequency (a.left, fs, ratio * f) == Catch::Approx (ratio * f).margin (0.05));
        }
    }
    SECTION ("ES1: os tres modos do amplificador")
    {
        auto p = open (Synth::Es1);
        change (p, Synth::Es1, "Amp Vel Min", 100); change (p, Synth::Es1, "Amp Vel Max", 100);
        change (p, Synth::Es1, "Attack", 200); change (p, Synth::Es1, "Decay", 60); change (p, Synth::Es1, "Sustain", 0); change (p, Synth::Es1, "Release", 5);
        auto level = [&] (float mode, size_t from) { change (p, Synth::Es1, "Amp Mode", mode); return toDb (rms (playNote (p, 57, 0.8).left, from, 1200)); };
        CHECK (level (2, 480) > level (0, 480) + 12);        // GateR: sem ataque
        CHECK (level (0, 33600) > level (1, 33600) + 40);    // ADSR: a sustentacao em zero cala a nota
        CHECK (level (2, 33600) == Catch::Approx (level (0, 33600)).margin (1.0));
    }
    SECTION ("ES1: o volume vai do minimo ao maximo com a velocidade")
    {
        auto p = open (Synth::Es1);
        change (p, Synth::Es1, "Amp Mode", 2);
        change (p, Synth::Es1, "Amp Vel Min", 25); change (p, Synth::Es1, "Amp Vel Max", 100);
        const double loud = rms (playNote (p, 57, 0.4, fs, 1.0f).left, 9600), soft = rms (playNote (p, 57, 0.4, fs, 1.0f / 127.0f).left, 9600);
        CHECK (toDb (soft / loud) == Catch::Approx (toDb (0.25 + 0.75 / 127)).margin (0.3));
    }
    SECTION ("ES P: cinco ondas ao mesmo tempo, cada uma na sua oitava")
    {
        auto p = open (Synth::EsP);
        change (p, Synth::EsP, "Amp Mode", 0);
        const std::pair<const char*, double> parts[] { { "Triangle", 1 }, { "Sawtooth", 1 }, { "Square", 1 }, { "-1 Octave", 0.5 }, { "-2 Octaves", 0.25 } };
        for (const auto& [name, ratio] : parts)
        {
            for (const auto& other : parts) change (p, Synth::EsP, other.first, 0);
            change (p, Synth::EsP, name, 100);
            const auto a = playNote (p, 69, 0.7);
            INFO (name);
            CHECK (tone (a, ratio * f) > -40);
            CHECK (tone (a, ratio * f) > tone (a, 0.5 * ratio * f) + 40);
        }
        for (const auto& other : parts) change (p, Synth::EsP, other.first, 0);
        change (p, Synth::EsP, "Noise", 100);
        CHECK (toDb (rms (playNote (p, 69, 0.5).left)) > -45);
    }
    SECTION ("ES E: o LFO e vibrato na serra e largura no pulso")
    {
        auto p = open (Synth::EsE);
        change (p, Synth::EsE, "Vib/PWM", 40); change (p, Synth::EsE, "Speed", 5);
        CHECK (targetNames()[(size_t) p.i (P::router (0, P::RTarget))] == targetNames()[(size_t) Target::Pitch123]);
        change (p, Synth::EsE, "Wave", 2);
        CHECK (p.i (P::router (0, P::RTarget)) == (int) Target::Osc2Wave);
        CHECK (familyControl (Synth::EsE, "Vib/PWM")->get (p) == Catch::Approx (40).margin (0.1));
        change (p, Synth::EsE, "Attack", 0);
        const auto a = playNote (p, 69, 1.2);
        CHECK (measureFrequency (a.left, fs, f, 9600, 32768) == Catch::Approx (f).margin (1.0));        // a afinacao nao treme
    }
    SECTION ("EFM1: portadora, modulador e razoes ate 36")
    {
        auto p = open (Synth::Efm1);
        for (const char* c : { "Env to FM", "FM Intensity", "Velocity" }) change (p, Synth::Efm1, c, 0);
        change (p, Synth::Efm1, "Vol Sustain", 1);
        const double low = noteToHz (45);
        for (const auto& [h, ratio] : { std::pair { 0.0f, 0.5 }, { 1.0f, 1.0 }, { 3.0f, 3.0 }, { 7.0f, 7.0 }, { 12.0f, 12.0 }, { 36.0f, 36.0 } })
        {
            change (p, Synth::Efm1, "Carrier Harmonic", h);
            INFO (h);
            CHECK (cents (measureFrequency (playNote (p, 45, 0.7).left, fs, ratio * low), ratio * low) == Catch::Approx (0).margin (1.0));
        }
        change (p, Synth::Efm1, "Carrier Harmonic", 5);
        change (p, Synth::Efm1, "FM Intensity", 0.2f);
        const auto a = playNote (p, 57, 0.7);
        const double g = noteToHz (57);
        CHECK (tone (a, 6 * g) > -45);                       // bandas laterais a um harmonico da portadora
        CHECK (tone (a, 4 * g) > -45);
        CHECK (tone (a, 4.5 * g) < tone (a, 4 * g) - 30);
        change (p, Synth::Efm1, "FM Intensity", 0);
        change (p, Synth::Efm1, "Carrier Harmonic", 1);
        change (p, Synth::Efm1, "Sub Osc Level", 1);
        const auto sub = playNote (p, 57, 0.7);
        CHECK (tone (sub, 0.5 * g) == Catch::Approx (tone (sub, g)).margin (1.5));
        change (p, Synth::Efm1, "Sub Osc Level", 0);
        change (p, Synth::Efm1, "Fixed Carrier", 1);
        const double first = measureFrequency (playNote (p, 48, 0.7).left, fs, noteToHz (60)), second = measureFrequency (playNote (p, 72, 0.7).left, fs, noteToHz (60));
        CHECK (std::fabs (cents (first, second)) < 3.0);
    }
}
