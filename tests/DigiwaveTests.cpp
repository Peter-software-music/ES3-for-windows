// Digiwaves importadas: leitura de WAV e AIFF, reconhecimento do conjunto do ES2 e bancos por oscilador.
// As ondas usadas aqui sao sinteticas; nenhuma Digiwave da Apple acompanha o ES3.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "TestTools.h"
#include "WaveBuilder.h"
#include "dsp/DigiwaveImport.h"

using namespace es3;
using namespace es3::test;
using Catch::Approx;

namespace
{
std::vector<float> cycle (size_t n, double period, std::initializer_list<double> amplitudes)
{
    std::vector<float> x (n);
    for (size_t i = 0; i < n; ++i)
    {
        int k = 0;
        double v = 0;
        for (double a : amplitudes) { ++k; v += a * std::sin (2 * kPi * k * (double) i / period + 0.3 * k); }
        x[i] = (float) v;
    }
    return x;
}

double amplitude (const DigiwaveSource& s, int k) { return std::hypot (s.c[(size_t) k], s.s[(size_t) k]); }
}

TEST_CASE ("Importador: WAV e AIFF em todos os formatos dao a mesma onda", "[digiwaves][importar]")
{
    const auto x = cycle (600, 600, { 0.5, 0.25, 0.1 });
    for (int bits : { 8, 16, 24, 32, -32, -64 })               // negativo = ponto flutuante
        for (int channels : { 1, 2 })
            for (bool aiff : { false, true })
            {
                INFO ((aiff ? "AIFF " : "WAV ") << bits << " bits, " << channels << " canais");
                const auto file = aiff ? aiffFile (x, 48000, bits, channels) : wavFile (x, 48000, bits, channels);
                WaveFile w;
                std::string error;
                REQUIRE (readWaveFile (file.data(), file.size(), w, error));
                REQUIRE (w.sampleRate == 48000.0);
                REQUIRE (w.samples.size() == x.size());
                double worst = 0;
                for (size_t i = 0; i < x.size(); ++i) worst = std::max (worst, (double) std::fabs (w.samples[i] - x[i]));
                REQUIRE (worst < (bits == 8 ? 0.01 : 1.0e-4));

                DigiwaveSource s;
                REQUIRE (analyseWave (w, "teste", s, error));
                REQUIRE (amplitude (s, 1) == Approx (0.5).margin (0.005));
                REQUIRE (amplitude (s, 2) == Approx (0.25).margin (0.005));
                REQUIRE (amplitude (s, 3) == Approx (0.1).margin (0.005));
                REQUIRE (amplitude (s, 4) == Approx (0.0).margin (0.005));
            }
}

TEST_CASE ("Importador: um do3 cortado na amostra mais proxima nao cria harmonicos falsos", "[digiwaves][importar]")
{
    // 48 kHz: o ciclo tem 183,47 amostras, e o arquivo, 183 ou 184 (ou meia oitava acima disso)
    const double c4 = 48000 / noteToHz (60);
    for (auto [n, period] : { std::pair { 183, c4 }, { 184, c4 }, { 91, c4 / 2 }, { 92, c4 / 2 } })
    {
        WaveFile w;
        w.sampleRate = 48000;
        w.samples = cycle ((size_t) n, period, { 1.0, 0.0, 0.3 });
        DigiwaveSource s;
        std::string error;
        REQUIRE (analyseWave (w, "c4", s, error));
        INFO (n << " amostras");
        REQUIRE (amplitude (s, 1) == Approx (1.0).margin (0.002));
        REQUIRE (amplitude (s, 3) == Approx (0.3).margin (0.002));
        for (int k : { 2, 4, 5, 9, 20, 40 }) REQUIRE (amplitude (s, k) < 0.002);
    }
}

TEST_CASE ("Importador: arquivos impossiveis sao recusados com explicacao", "[digiwaves][importar]")
{
    auto refuses = [] (const std::vector<std::uint8_t>& f)
    {
        WaveFile w;
        DigiwaveSource s;
        std::string error;
        const bool ok = readWaveFile (f.data(), f.size(), w, error) && analyseWave (w, "x", s, error);
        return ! ok && ! error.empty();
    };
    const auto good = wavFile (cycle (100, 100, { 1.0 }), 44100, 16, 1);
    REQUIRE_FALSE (refuses (good));
    REQUIRE (refuses ({}));
    REQUIRE (refuses ({ 'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E' }));
    REQUIRE (refuses (wavFile (std::vector<float> (100, 0.0f), 44100, 16, 1)));                  // silencio
    REQUIRE (refuses (wavFile (cycle (kMaxCycleLength + 1, 100, { 1.0 }), 44100, 16, 1)));       // gravacao longa
    REQUIRE (refuses (wavFile (cycle (4, 4, { 1.0 }), 44100, 16, 1)));

    // qualquer corte ou estrago no arquivo: nunca le fora dele (conferido tambem pelo AddressSanitizer)
    Random rng (3);
    for (const auto& original : { good, aiffFile (cycle (100, 100, { 1.0 }), 44100, 24, 2) })
        for (int i = 0; i < 3000; ++i)
        {
            auto f = original;
            if (i % 2 == 0) f.resize (rng.next() % f.size());
            for (int k = 0; k < 4 && ! f.empty(); ++k) f[rng.next() % std::min<size_t> (f.size(), 64)] = (std::uint8_t) rng.next();
            WaveFile w;
            std::string error;
            if (readWaveFile (f.data(), f.size(), w, error)) for (float v : w.samples) REQUIRE (std::isfinite (v));
        }
}

TEST_CASE ("O conjunto do ES2 e reconhecido pelos nomes e posto na ordem original", "[digiwaves][importar]")
{
    REQUIRE (std::string (es2DigiwaveNames()[0]) == "sine");
    REQUIRE (std::string (es2DigiwaveNames()[99]) == "iron2");
    for (int i = 0; i < kNumDigiwaves; ++i)
    {
        const std::string n = es2DigiwaveNames()[(size_t) i];
        REQUIRE (es2DigiwaveNumber (n) == i);                                          // nomes sem repeticao
        REQUIRE (es2DigiwaveNumber (n + ".aif") == i);
        REQUIRE (es2DigiwaveNumber ("ES2/DigiWaves/" + n + ".WAV") == i);
    }
    REQUIRE (es2DigiwaveNumber ("012 puls2.wav") == 12);
    REQUIRE (es2DigiwaveNumber ("Glas1.wav") == 1);
    REQUIRE (es2DigiwaveNumber ("5th.aif") == 98);
    REQUIRE (es2DigiwaveNumber ("minha onda.wav") == -1);
    REQUIRE (es2DigiwaveNumber ("123.wav") == -1);

    std::vector<std::string> names;
    std::vector<DigiwaveSource> waves;
    for (int i = kNumDigiwaves; --i >= 0;)                        // fora de ordem e sem a "glas2"
    {
        if (i == 2) continue;
        DigiwaveSource s;
        s.name = es2DigiwaveNames()[(size_t) i];
        s.s[1] = 1.0 + i;
        names.push_back (s.name + ".aif");
        waves.push_back (s);
    }
    REQUIRE (looksLikeEs2Set (names));
    REQUIRE_FALSE (looksLikeEs2Set ({ "saw.aif", "sine.aif", "square.aif", "triangle.aif" }));
    REQUIRE (arrangeAsEs2 (waves) == 1);
    REQUIRE (waves.size() == (size_t) kNumDigiwaves);
    REQUIRE (waves[0].name == "sine");
    REQUIRE (waves[98].s[1] == 99.0);
    REQUIRE (waves[2].name == digiwaveNames()[(size_t) nativeForEs2 (2)]);              // a que falta: a nativa mais parecida
}

TEST_CASE ("Cada oscilador toca o proprio banco de Digiwaves", "[digiwaves][osciladores]")
{
    // banco com duas ondas: fundamental pura e segundo harmonico puro
    std::vector<DigiwaveSource> list (2);
    list[0].name = "um"; list[0].s[1] = 1.0;
    list[1].name = "dois"; list[1].s[2] = 1.0;
    const DigiwaveBank bank (list);
    REQUIRE (bank.count() == 2);
    REQUIRE (bank.name (1) == "dois");

    const double f0 = noteToHz (57);
    auto levels = [&] (float digi, bool own, float modulation)
    {
        auto p = plainPatch();
        p[P::Osc1Wave] = 0; p[P::Osc1Digi] = digi; p[P::Aliasing] = 0;
        p[P::router (5, P::RTarget)] = (float) (int) Target::Osc1Wave;
        p[P::router (5, P::RSource)] = (float) (int) Source::Max;
        p[P::router (5, P::RInt)] = modulation;
        Session s (p);
        if (own) s.engine.setBank (0, &bank);
        s.engine.noteOn (57, 1.0f);
        const auto a = s.render (1.0);
        return std::pair { toneAmplitude (a.left, a.fs, f0, 4800, 38400), toneAmplitude (a.left, a.fs, 2 * f0, 4800, 38400) };
    };
    const auto [a1, a2] = levels (1, true, 0);
    REQUIRE (a1 > 0.1); REQUIRE (a2 < 0.001);
    const auto [b1, b2] = levels (2, true, 0);
    REQUIRE (b1 < 0.001); REQUIRE (b2 > 0.1);
    const auto [c1, c2] = levels (77, true, 0);                 // alem do fim do banco: a ultima onda
    REQUIRE (c1 < 0.001); REQUIRE (c2 > 0.1);
    const auto [d1, d2] = levels (1, true, 1.0f);               // a modulacao percorre so as ondas que existem
    REQUIRE (d1 < 0.001); REQUIRE (d2 > 0.1);
    const auto [n1, n2] = levels (1, false, 0);                 // sem banco proprio: a primeira nativa (senoide)
    REQUIRE (n1 > 0.1); REQUIRE (n2 < 0.001);
}

TEST_CASE ("Ondas basicas: reconhecidas pelo nome do arquivo, sem confundir com as Digiwaves do ES2", "[digiwaves][ondas]")
{
    const std::pair<const char*, BasicWave> right[] = {
        { "sine", BasicWave::Sine }, { "Sine.wav", BasicWave::Sine }, { "ES2 Sine Wave.aif", BasicWave::Sine }, { "seno.wav", BasicWave::Sine },
        { "triangle.wav", BasicWave::Triangle }, { "Osc1_Tri.wav", BasicWave::Triangle }, { "saw.aif", BasicWave::Saw }, { "03 Sawtooth.wav", BasicWave::Saw },
        { "ES2_Osc2-Sawtooth C3.wav", BasicWave::Saw }, { "SQUARE.WAV", BasicWave::Square }, { "sqr.wav", BasicWave::Square }, { "rect.wav", BasicWave::Square },
        { "pulse.wav", BasicWave::Pulse }, { "Pasta/es2/Pulse Wave.wav", BasicWave::Pulse } };
    for (const auto& [name, wave] : right) { INFO (name); REQUIRE (basicWaveNumber (name) == (int) wave); }
    for (const auto* other : es2DigiwaveNames()) { INFO (other); REQUIRE (basicWaveNumber (other) == (std::string (other) == "sine" ? 0 : -1)); }
    for (const char* other : { "saw1.wav", "ES2 saw3.aif", "12 sqr1.wav", "puls2", "sino.wav", "sawmill.wav", "", "123", "wave", "es2", "voz.wav", "square1.wav" }) { INFO (other); REQUIRE (basicWaveNumber (other) == -1); }
}
