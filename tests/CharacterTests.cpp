// O carater classico (1.5.4): curva do Cut, ressonancia no fim do curso, Drive, Distortion Hard, brilho das ondas, resposta a
// velocity e as camadas do oscilador 1. O som das versoes anteriores e medido nos outros arquivos.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "TestTools.h"
#include "presets/Preset.h"

using namespace es3;
using namespace es3::test;
using Catch::Approx;

namespace
{
Patch classicPatch()
{
    auto p = plainPatch();
    p[P::Character] = (float) SoundCharacter::Classic;
    p[P::Aliasing] = 0;
    return p;
}
Patch filtered (int which)
{
    auto p = classicPatch();
    p[P::FltOn] = 1;
    p[P::FltBlend] = which == 1 ? -1.0f : 1.0f;
    return p;
}
// nivel dos harmonicos entre lo e hi, em dB
double band (const Audio& a, double f0, double lo, double hi)
{
    double e = 0;
    for (int k = (int) std::ceil (lo / f0); k * f0 < hi; ++k) { const double v = toneAmplitude (a.left, a.fs, k * f0, 9600, 32768); e += v * v; }
    return 10 * std::log10 (e + 1e-14);
}
std::vector<double> harmonics (const Audio& a, double f0, int count)
{
    std::vector<double> h;
    for (int k = 1; k <= count; ++k) h.push_back (toneAmplitude (a.left, a.fs, k * f0, 9600, 0));
    return h;
}
}

TEST_CASE ("Carater classico: o Cut em 0,400 corta onde a versao 1.5.3 cortava em 0,608", "[carater]")
{
    CHECK (classicCut (0.4f) == Approx (0.608f).margin (0.001));
    CHECK (classicCut (0.0f) == 0.0f);
    CHECK (classicCut (1.0f) == 1.0f);
    for (float c : { 0.05f, 0.3f, 0.7f, 0.95f }) CHECK (classicKnob (classicCut (c)) == Approx (c).margin (1e-4));
    float v = 0;
    REQUIRE (textToValue (P::Flt1Cut, "800 Hz", v));
    CHECK (cutoffHz (classicCut (v)) == Approx (800).epsilon (0.001));

    const double f0 = noteToHz (45);
    auto now = filtered (1), old = now;
    now[P::Flt1Cut] = 0.4f;
    old[P::Flt1Cut] = 0.608f; old[P::Character] = (float) SoundCharacter::Version153;
    const auto a = playNote (now, 45, 1.0), b = playNote (old, 45, 1.0);
    CHECK (band (a, f0, 200, 3000) == Approx (band (b, f0, 200, 3000)).margin (0.5));
    CHECK (band (a, f0, 12000, 18000) > band (b, f0, 12000, 18000) + 3);              // passa um pouco mais de agudos
}

TEST_CASE ("Carater classico: com o corte no maximo, a ressonancia realca de 10 a 20 kHz", "[carater]")
{
    const double f0 = noteToHz (45);
    for (int which : { 1, 2 })
        for (double fs : { 44100.0, 48000.0, 96000.0 })
        {
            INFO ("filtro " << which << ", " << fs << " Hz");
            auto p = filtered (which);
            p[P::Flt2Slope] = 0;                                   // 12 dB, como o filtro 1
            const auto flat = playNote (p, 45, 1.0, fs);
            p[which == 1 ? P::Flt1Res : P::Flt2Res] = 0.6f;
            const auto high = playNote (p, 45, 1.0, fs);
            CHECK (band (high, f0, 10000, 19000) > band (flat, f0, 10000, 19000) + 3);
            CHECK (std::fabs (band (high, f0, 100, 3000) - band (flat, f0, 100, 3000)) < 0.6);

            // acima de 80% aparecem frequencias que nao sao da nota
            auto strange = [&] (float r)
            {
                p[which == 1 ? P::Flt1Res : P::Flt2Res] = r;
                return inharmonicDb (playNote (p, 45, 1.0, fs).left, fs, f0, 9600, 32768);
            };
            CHECK (strange (1.0f) > strange (0.6f) + 15);
        }
}

TEST_CASE ("Carater classico: o Drive satura mais e aumenta menos o volume", "[carater][drive]")
{
    auto run = [] (SoundCharacter c, float drive, float wave)
    {
        auto p = filtered (1);
        p[P::Character] = (float) c; p[P::FltDrive] = drive; p[P::Osc1Wave] = wave;
        return playNote (p, 57, 1.0);
    };
    const double f0 = noteToHz (57);
    auto harmonic = [&] (const Audio& a, int k) { return toDb (toneAmplitude (a.left, a.fs, k * f0, 9600, 32768) / toneAmplitude (a.left, a.fs, f0, 9600, 32768)); };
    const auto classic = SoundCharacter::Classic, before = SoundCharacter::Version153;
    double last = -100;
    for (float d : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f })
    {
        const double level = toDb (rms (run (classic, d, 2).left, 9600));
        CHECK (level > last);
        last = level;
    }
    const double off = toDb (rms (run (classic, 0, 2).left, 9600));
    CHECK (last - off < 7.0);
    CHECK (last < toDb (rms (run (before, 1, 2).left, 9600)) - 1.5);
    const auto now = run (classic, 1, 5), then = run (before, 1, 5);                  // senoide: so os harmonicos do Drive
    for (int k : { 3, 5, 7, 9 }) { INFO (k); CHECK (harmonic (now, k) > harmonic (then, k) + 3); }
}

TEST_CASE ("Carater classico: o Hard da distorcao e bem mais agressivo, sem saltar de volume", "[carater][distortion]")
{
    auto run = [] (SoundCharacter c, float amount, int hard = 1)
    {
        auto p = classicPatch();
        p[P::Character] = (float) c; p[P::DistAmount] = amount; p[P::DistHard] = (float) hard; p[P::Osc1Wave] = 5;
        return playNote (p, 57, 1.0);
    };
    const double f0 = noteToHz (57), dry = toDb (rms (run (SoundCharacter::Classic, 0).left, 9600));
    auto dirt = [&] (const Audio& a) { double e = 0; for (int k = 2; k < 40; ++k) { const double v = toneAmplitude (a.left, a.fs, k * f0, 9600, 32768); e += v * v; } return toDb (std::sqrt (e) / toneAmplitude (a.left, a.fs, f0, 9600, 32768)); };
    for (float d : { 0.1f, 0.25f, 0.5f, 1.0f })
    {
        INFO (d);
        const auto now = run (SoundCharacter::Classic, d), then = run (SoundCharacter::Version153, d);
        CHECK (dirt (now) > dirt (then) + 1.0);
        CHECK (dirt (now) > dirt (run (SoundCharacter::Classic, d, 0)) + 1.0);
        CHECK (std::fabs (toDb (rms (now.left, 9600)) - dry) < 7.0);
    }
    CHECK (run (SoundCharacter::Classic, 0.6f, 0).left == run (SoundCharacter::Version153, 0.6f, 0).left);       // o Soft nao mudou
}

TEST_CASE ("Carater classico: as ondas do ES3 ganham agudos; as importadas ficam como sao", "[carater][osciladores]")
{
    const double f0 = noteToHz (45);
    BasicWaves::Sources sources;
    auto& saw = sources[(size_t) BasicWave::Saw];
    saw.name = "saw"; saw.harmonics = 128;
    for (int k = 1; k <= kDigiHarmonics; ++k) saw.s[(size_t) k] = 1.0 / k;
    const BasicWaves imported (sources);
    auto run = [&] (float wave, SoundCharacter c, const BasicWaves* waves)
    {
        auto p = classicPatch();
        p[P::Osc1Wave] = wave; p[P::Character] = (float) c;
        Session s (p);
        s.engine.setBasicWaves (waves);
        s.engine.noteOn (45, 1.0f);
        return s.render (1.0);
    };
    for (float wave : { 1.0f, 2.0f, 3.0f, 4.0f })
    {
        INFO (wave);
        const auto now = run (wave, SoundCharacter::Classic, nullptr), then = run (wave, SoundCharacter::Version153, nullptr);
        auto gain = [&] (double lo, double hi) { return band (now, f0, lo, hi) - band (then, f0, lo, hi); };
        CHECK (gain (100, 1000) == Approx (0.0).margin (0.1));
        CHECK (gain (4000, 6000) < 1.5);
        CHECK (gain (9000, 12000) > 1.4);
        CHECK (gain (14000, 19000) > 2.2);
        CHECK (gain (14000, 19000) < 4.0);
    }
    CHECK (run (2, SoundCharacter::Classic, &imported).left == run (2, SoundCharacter::Version153, &imported).left);
}

TEST_CASE ("Velocity: volume e pan ajustaveis para qualquer som", "[velocity]")
{
    auto p = classicPatch();
    auto level = [&] (float velocity) { const auto a = playNote (p, 57, 0.4, 48000, velocity); return std::pair { rms (a.left, 4800), rms (a.right, 4800) }; };
    CHECK (level (0.2f).first == Approx (level (1.0f).first).epsilon (0.001));        // ENV 3 Vel e os dois ajustes em zero
    p[P::VelVolume] = 1;
    CHECK (level (0.5f).first == Approx (0.25 * level (1.0f).first).epsilon (0.01));
    p[P::VelVolume] = 0;
    p[P::VelPan] = 1;
    const auto soft = level (0.1f), middle = level (0.5f), loud = level (1.0f);
    CHECK (soft.first > 4 * soft.second);
    CHECK (middle.first == Approx (middle.second).epsilon (0.01));
    CHECK (loud.second > 100 * loud.first);
    p[P::VelPan] = -1;
    CHECK (level (1.0f).first > 100 * level (1.0f).second);
}

TEST_CASE ("Camadas do oscilador 1: tres formas juntas e duas oitavas abaixo", "[osciladores][camadas]")
{
    const double f0 = noteToHz (57);
    auto alone = [] (int layer)
    {
        auto p = plainPatch();
        p[P::Aliasing] = 0;
        p[P::LayerTriangle + layer] = 1;
        return p;
    };
    for (int l : { 0, 1, 2 })                                                           // cada forma sozinha e a do botao
    {
        INFO (l);
        auto usual = plainPatch();
        usual[P::Aliasing] = 0; usual[P::Osc1Wave] = (float) (l + 1);
        const auto a = playNote (alone (l), 57, 0.5), b = playNote (usual, 57, 0.5);
        const auto x = harmonics (a, f0, 9), y = harmonics (b, f0, 9);
        for (size_t k = 0; k < 9; ++k) CHECK (x[k] == Approx (y[k]).margin (1e-4));
    }
    for (int l : { 3, 4 })
    {
        const double low = f0 / (l == 3 ? 2 : 4);
        const auto a = playNote (alone (l), 57, 1.0);
        const auto h = harmonics (a, low, 7);
        INFO (l);
        CHECK (toDb (h[2] / h[0]) == Approx (toDb (1.0 / 3)).margin (0.1));
        CHECK (toDb (h[1] / h[0]) < -60);
        CHECK (inharmonicDb (a.left, a.fs, low, 9600, 32768) < -55);
    }
    // a soma e a soma das partes, com as fases presas umas as outras
    auto all = plainPatch();
    all[P::Aliasing] = 0;
    for (int l = 0; l < kNumLayers; ++l) all[P::LayerTriangle + l] = 0.2f;
    const auto sum = playNote (all, 57, 0.3);
    std::vector<double> parts (sum.size(), 0.0);
    for (int l = 0; l < kNumLayers; ++l) { auto p = alone (l); p[P::LayerTriangle + l] = 0.2f; const auto a = playNote (p, 57, 0.3); for (size_t i = 0; i < parts.size(); ++i) parts[i] += a.left[i]; }
    double worst = 0;
    for (size_t i = 0; i < parts.size(); ++i) worst = std::max (worst, std::fabs (parts[i] - sum.left[i]));
    CHECK (worst < 1.0e-4);
}

TEST_CASE ("Presets ate a 1.5.3 continuam com o som e o volume daquela versao", "[presets][carater]")
{
    std::string error;
    const auto old = readPresets ("ES3 preset\nformat = 3\nname = Antigo\nflt1_cutoff = 800 Hz\n", error);
    REQUIRE (old.size() == 1);
    CHECK (old[0].patch[P::Volume] == -3.0f);
    CHECK (old[0].patch.i (P::Character) == (int) SoundCharacter::Version153);
    CHECK (cutoffHz (old[0].patch[P::Flt1Cut]) == Approx (800).epsilon (0.001));
    const auto recent = readPresets ("ES3 preset\nformat = 4\nname = Novo\n", error);
    REQUIRE (recent.size() == 1);
    CHECK (recent[0].patch.v == Patch().v);
    CHECK (Patch()[P::Volume] == 0.0f);
}
