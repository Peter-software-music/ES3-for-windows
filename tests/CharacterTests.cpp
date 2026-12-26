// O carater do som do ES3: curva do Cut, ressonancia no fim do curso, Drive, Distortion Hard, brilho das ondas, resposta a velocity
// e as camadas do oscilador 1. No fim, o que acontece com presets da 1.5.3, que tinha outro som.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "TestTools.h"
#include "presets/Preset.h"

using namespace es3;
using namespace es3::test;
using Catch::Approx;

namespace
{
Patch plain()
{
    auto p = plainPatch();
    p[P::Aliasing] = 0;
    return p;
}
Patch filtered (int which)
{
    auto p = plain();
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

TEST_CASE ("Botao Cut: em 0,400 o corte fica em 0,608 do caminho, como no ES2", "[carater]")
{
    CHECK (cutFromKnob (0.4f) == Approx (0.608f).margin (0.001));
    CHECK (cutFromKnob (0.0f) == 0.0f);
    CHECK (cutFromKnob (1.0f) == 1.0f);
    for (float c : { 0.05f, 0.3f, 0.7f, 0.95f }) CHECK (knobFromCut (cutFromKnob (c)) == Approx (c).margin (1e-4));
    float v = 0;
    REQUIRE (textToValue (P::Flt1Cut, "800 Hz", v));
    CHECK (cutoffHz (cutFromKnob (v)) == Approx (800).epsilon (0.001));
}

TEST_CASE ("Com o corte no maximo, a ressonancia vira um shelf plano de 8,5 a 20 kHz", "[carater][ressonancia]")
{
    const double f0 = noteToHz (57);
    const std::vector<double> edges { 60, 1000, 3000, 8500, 10000, 12000, 14000, 16000, 18000, 19800 };       // o shelf comeca na quarta faixa
    // energia dos harmonicos de cada faixa
    auto levels = [&] (const Audio& a)
    {
        const size_t n = 32768;
        const auto spectrum = powerSpectrum (a.left, 9600, n);
        const double bin = a.fs / (double) n;
        std::vector<double> sums (edges.size() - 1, 1e-12);
        for (size_t i = 4; i < spectrum.size(); ++i)
        {
            const double f = (double) i * bin;
            if (std::fabs (f - std::max (1.0, std::round (f / f0)) * f0) > 5.0 * bin) continue;
            for (size_t b = 0; b < sums.size(); ++b) if (f >= edges[b] && f < edges[b + 1]) sums[b] += spectrum[i];
        }
        return sums;
    };
    auto check = [&] (Patch p, int res, double fs, Quality quality)
    {
        auto play = [&] (float r)
        {
            p[res] = r;
            Session s (p, fs);
            s.engine.setQuality (quality);
            s.engine.reset();
            s.engine.noteOn (57, 1.0f);
            return s.render (1.0);
        };
        const auto flat = levels (play (0.0f));
        for (float r : { 0.25f, 0.5f, 0.74f, 1.0f })
        {
            INFO (spec (res).id << " = " << r << ", " << fs << " Hz, qualidade " << (int) quality);
            const auto now = levels (play (r));
            for (size_t b = 0; b < now.size(); ++b)
            {
                const double gain = 10 * std::log10 (now[b] / flat[b]);
                INFO (edges[b] << " Hz: " << gain << " dB");
                if (b < 2) CHECK (std::fabs (gain) < 0.4);                                              // os graves e os medios nao mudam
                if (b > 2) CHECK (gain == Approx (24.0 * r).margin (1.6));                              // todos os agudos sobem juntos, sem pico
            }
        }
        // perto do fim do curso surgem frequencias que nao sao da nota
        auto strange = [&] (float r) { return inharmonicDb (play (r).left, fs, f0, 9600, 32768); };
        CHECK (strange (1.0f) > strange (0.6f) + 8);
    };
    for (int which : { 1, 2 })
        for (double fs : { 44100.0, 48000.0, 96000.0 })
            check (filtered (which), which == 1 ? P::Flt1Res : P::Flt2Res, fs, Quality::Default);
    check (filtered (2), P::Flt2Res, 44100, Quality::HQ);
    // em serie, com um overdrive entre os filtros, e em paralelo com os dois soando: o caso do som inicial
    for (float series : { 1.0f, 0.0f })
        for (int res : { P::Flt1Res, P::Flt2Res })
        {
            auto p = plain();
            p[P::FltOn] = 1; p[P::FltBlend] = series > 0 ? 0.0f : (res == P::Flt1Res ? -1.0f : 1.0f); p[P::FltSeries] = series; p[P::FltDrive] = series > 0 ? 0.4f : 0.0f;
            check (p, res, 48000, Quality::Default);
        }
}

TEST_CASE ("O shelf da ressonancia so existe com o corte no maximo", "[carater][ressonancia]")
{
    const double f0 = noteToHz (45);
    for (int which : { 1, 2 })
    {
        const int res = which == 1 ? P::Flt1Res : P::Flt2Res, cut = which == 1 ? P::Flt1Cut : P::Flt2Cut;
        auto p = filtered (which);
        p[P::Flt2Slope] = 0;
        auto gain = [&] (double lo, double hi)                       // o que a ressonancia muda em uma faixa
        {
            auto q = p;
            q[res] = 0;
            return band (playNote (p, 45, 1.0), f0, lo, hi) - band (playNote (q, 45, 1.0), f0, lo, hi);
        };
        p[res] = 0.7f;
        INFO ("filtro " << which);
        CHECK (gain (8500, 10000) > 14);
        for (float knob : { 0.94f, 0.9f, 0.8f })                     // fora do maximo, ela volta a ser um pico no corte
        {
            INFO ("Cut " << knob);
            p[cut] = knob;
            const double hz = cutoffHz (cutFromKnob (knob));
            const double peak = gain (hz * 0.93, hz * 1.04), above = gain (hz * 1.25, 21500), below = gain (hz * 0.3, hz * 0.5);
            CHECK (peak > 12);
            CHECK (above < peak - 8);
            CHECK (below < peak - 9);
        }
        // o que vale e o botao: uma modulacao que passa do maximo nao cria o shelf, e uma que fecha o filtro o desfaz
        auto modulate = [&] (float amount) { p[P::router (4, P::RTarget)] = (float) (int) Target::Cut12; p[P::router (4, P::RSource)] = (float) (int) Source::Max; p[P::router (4, P::RInt)] = amount; };
        modulate (1);
        CHECK (gain (8500, 10000) < 5);
        p[cut] = 1;
        CHECK (gain (8500, 10000) > 14);
        modulate (-0.25f);
        CHECK (gain (8500, 10000) < 5);
    }

    // o acaso do Analog mexe um pouco no corte de cada voz, mas nao tira o shelf de nenhuma
    auto p = filtered (2);
    p[P::Analog] = 1;
    for (int note : { 40, 45, 52, 57 })
    {
        auto q = p;
        q[P::Flt2Res] = 0.6f;
        const double f = noteToHz (note);
        auto treble = [&] (const Patch& patch) { const auto s = powerSpectrum (playNote (patch, note, 1.0).left, 9600, 32768); double e = 0; for (size_t i = 6144; i < 12288; ++i) e += s[i]; return 10 * std::log10 (e); };
        INFO (f);
        CHECK (treble (q) - treble (p) > 10);                       // de 9 a 18 kHz
    }

    // com FM no filtro 2, o corte nunca esta parado no maximo: a ressonancia segue sendo a do filtro
    auto throughFm = [] (ResonanceBand b, float knob = 1.0f)
    {
        FilterTargets t;
        t.series = false; t.blend = 1; t.cut2 = t.knob[1] = knob; t.res2 = 0.7f; t.fm = 0.3f; t.band[1] = b;
        std::vector<float> x (9600), sine (9600);
        for (size_t i = 0; i < x.size(); ++i) { x[i] = 0.002f * (float) std::sin (2 * kPi * 12000 * (double) i / 48000); sine[i] = (float) std::sin (2 * kPi * 100 * (double) i / 48000); }
        FilterSection f;
        f.snapTo (t, 48000);
        for (size_t i = 0; i + kTick <= x.size(); i += kTick) { f.setTargets (t, kTick, 48000); f.process (kTick, x.data() + i, sine.data() + i); }
        return toDb (rms (x, 4800));
    };
    CHECK (std::fabs (throughFm (ResonanceBand::Auto) - throughFm (ResonanceBand::Auto, 0.97f)) < 2);
    CHECK (std::fabs (throughFm (ResonanceBand::Auto) - throughFm (ResonanceBand::Shelf)) > 3);
}

TEST_CASE ("Ressonancias juntas: em serie, dois shelfs nao passam do ganho de um, e um apito nao e realcado pelo outro filtro", "[carater][ressonancia]")
{
    auto p = plain();
    p[P::FltOn] = 1;
    const double f0 = noteToHz (45);
    const double flat = band (playNote (p, 45, 1.0), f0, 10000, 19000);
    p[P::Flt1Res] = p[P::Flt2Res] = 0.7f;
    const double both = band (playNote (p, 45, 1.0), f0, 10000, 19000) - flat;
    CHECK (both > 0.7 * 24);
    CHECK (both < 24.5);

    p[P::Flt2Cut] = 0.86f; p[P::Flt2Res] = 1;                       // o filtro 2 oscila perto de 12 kHz
    p[P::Flt1Res] = 0;
    const double alone = peak (playNote (p, 45, 1.0).left, 9600);
    p[P::Flt1Res] = 1;
    CHECK (peak (playNote (p, 45, 1.0).left, 9600) < 1.3 * alone);
}

TEST_CASE ("Banda da ressonancia: pico largo, pico estreito e shelf em qualquer corte", "[carater][ressonancia]")
{
    for (int which : { 1, 2 })
    {
        auto gain = [&] (ResonanceBand b, float knob, float res, double hz, int slope = 2)
        {
            FilterTargets t;
            t.series = false; t.blend = which == 1 ? -1.0f : 1.0f; t.slope2 = slope;
            t.band[which - 1] = b;
            (which == 1 ? t.cut1 : t.cut2) = knob; (which == 1 ? t.res1 : t.res2) = res;
            FilterSection f;
            f.snapTo (t, 48000);
            std::vector<float> x (9600), none ((size_t) kTick);
            for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (0.002 * std::sin (2 * kPi * hz * (double) i / 48000));
            for (size_t i = 0; i + kTick <= x.size(); i += kTick) { f.setTargets (t, kTick, 48000); f.process (kTick, x.data() + i, none.data()); }
            return toDb (toneAmplitude (x, 48000, hz, 4800, 4800) / 0.002);
        };
        auto lift = [&] (ResonanceBand b, float knob, float res, double hz) { return gain (b, knob, res, hz) - gain (b, knob, 0, hz); };
        const float middle = (float) (std::log2 (1000.0 / 20.0) / 10.0);
        INFO ("filtro " << which);
        for (auto b : { ResonanceBand::Wide, ResonanceBand::Narrow })
            for (float r : { 0.3f, 0.6f, 1.0f })
            {
                INFO ("banda " << (int) b << ", ressonancia " << r);
                CHECK (lift (b, middle, r, 1000) > 23.0 * r);                                       // o pico segue o corte...
                CHECK (lift (b, 1.0f, r, 13000) > 23.0 * r);                                        // ... ate 13 kHz, com ele aberto
                CHECK (std::fabs (lift (b, middle, r, 60)) < 1.0);
            }
        // a uma oitava do meio, o largo ainda realca bastante e o estreito quase nada
        CHECK (lift (ResonanceBand::Wide, middle, 0.8f, 500) > 5);
        CHECK (lift (ResonanceBand::Narrow, middle, 0.8f, 500) < 1);
        CHECK (lift (ResonanceBand::Wide, 1.0f, 0.8f, 8500) > 7);
        CHECK (lift (ResonanceBand::Narrow, 1.0f, 0.8f, 8500) < 1.5);
        // a altura no corte e a mesma nas tres inclinacoes do filtro 2
        if (which == 2) for (int slope : { 0, 1 }) CHECK (gain (ResonanceBand::Wide, middle, 0.7f, 1000, slope) == Approx (gain (ResonanceBand::Wide, middle, 0.7f, 1000, 2)).margin (0.6));
        // o shelf nao olha para o corte
        for (float knob : { middle, 0.8f, 1.0f })
            for (double hz : { 9000.0, 12000.0, 16000.0 })
            {
                INFO ("Cut " << knob << ", " << hz << " Hz");
                CHECK (lift (ResonanceBand::Shelf, knob, 0.6f, hz) == Approx (14.4).margin (1.4));
                CHECK (std::fabs (lift (ResonanceBand::Shelf, knob, 0.6f, 1000)) < 0.3);
            }
    }
}

TEST_CASE ("Banda da ressonancia: trocar de formato, abrir e fechar o corte com uma nota soando nao causa estalo", "[carater][ressonancia][estabilidade]")
{
    for (int which : { 1, 2 })
    {
        auto p = filtered (which);
        p[P::Osc1Wave] = 5;                                         // uma senoide: qualquer salto aparece
        p[which == 1 ? P::Flt1Res : P::Flt2Res] = 0.7f;
        const int band = which == 1 ? P::Flt1Band : P::Flt2Band, cut = which == 1 ? P::Flt1Cut : P::Flt2Cut;
        Session s (p);
        s.engine.noteOn (45, 1.0f);
        auto all = s.render (0.2);
        auto more = [&] { const auto a = s.render (0.05); all.left.insert (all.left.end(), a.left.begin(), a.left.end()); };
        for (float b : { 3.0f, 1.0f, 2.0f, 0.0f, 3.0f }) { p[band] = b; s.engine.setPatch (p); more(); }
        p[band] = 0;
        for (float c : { 1.0f, 0.6f, 1.0f, 0.97f, 1.0f }) { p[cut] = c; s.engine.setPatch (p); more(); }
        double worst = 0, usual = 0;
        for (size_t i = 9600; i + 1 < all.left.size(); ++i)
        {
            const double bend = std::fabs (all.left[i + 1] - 2.0 * all.left[i] + all.left[i - 1]);          // um estalo e uma quina na onda
            if (i < 10800) usual = std::max (usual, bend); else worst = std::max (worst, bend);
        }
        INFO ("filtro " << which << ": " << worst << " contra " << usual);
        CHECK (worst < 0.02);
    }
}

TEST_CASE ("Drive: satura bastante e aumenta pouco o volume", "[carater][drive]")
{
    auto run = [] (float drive, float wave)
    {
        auto p = filtered (1);
        p[P::FltDrive] = drive; p[P::Osc1Wave] = wave;
        return playNote (p, 57, 1.0);
    };
    const double f0 = noteToHz (57);
    double last = -100;
    for (float d : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f })
    {
        const double level = toDb (rms (run (d, 2).left, 9600));
        CHECK (level > last);
        last = level;
    }
    CHECK (last - toDb (rms (run (0, 2).left, 9600)) < 7.0);
    // senoide: so os harmonicos do Drive, que diminuem devagar (3o, 5o, 7o, 9o), como nas gravacoes do ES2
    const auto full = harmonics (run (1, 5), f0, 9);
    const double expected[] { -12.5, -18.5, -24.2, -30.4 };
    for (int i = 0; i < 4; ++i) { INFO (3 + 2 * i); CHECK (toDb (full[(size_t) (2 + 2 * i)] / full[0]) == Approx (expected[i]).margin (0.5)); }
}

TEST_CASE ("Distortion Hard: bem mais agressiva que a Soft, sem saltar de volume", "[carater][distortion]")
{
    auto run = [] (float amount, int hard)
    {
        auto p = plain();
        p[P::DistAmount] = amount; p[P::DistHard] = (float) hard; p[P::Osc1Wave] = 5;
        return playNote (p, 57, 1.0);
    };
    const double f0 = noteToHz (57), dry = toDb (rms (run (0, 1).left, 9600));
    auto dirt = [&] (const Audio& a) { double e = 0; for (int k = 2; k < 40; ++k) { const double v = toneAmplitude (a.left, a.fs, k * f0, 9600, 32768); e += v * v; } return toDb (std::sqrt (e) / toneAmplitude (a.left, a.fs, f0, 9600, 32768)); };
    for (float d : { 0.1f, 0.25f, 0.5f, 1.0f })
    {
        INFO (d);
        const auto hard = run (d, 1);
        CHECK (dirt (hard) > dirt (run (d, 0)) + 1.0);
        CHECK (std::fabs (toDb (rms (hard.left, 9600)) - dry) < 7.0);
    }
}

TEST_CASE ("Brilho das ondas: as do ES3 ganham agudos; as importadas ficam como sao", "[carater][osciladores]")
{
    CHECK (sheen (1000) == Approx (0.0).margin (0.1));
    CHECK (sheen (5000) < 1.6);
    CHECK (sheen (10000) > 1.4);
    CHECK (sheen (16000) > 2.2);
    CHECK (sheen (19000) < 4.0);

    const double f0 = noteToHz (45);
    BasicWaves::Sources sources;
    auto& saw = sources[(size_t) BasicWave::Saw];
    saw.name = "saw"; saw.harmonics = 128;
    for (int k = 1; k <= kDigiHarmonics; ++k) saw.s[(size_t) k] = 1.0 / k;
    const BasicWaves imported (sources);
    auto run = [&] (float wave, const BasicWaves* waves)
    {
        auto p = plain();
        p[P::Osc1Wave] = wave;
        Session s (p);
        s.engine.setBasicWaves (waves);
        s.engine.noteOn (45, 1.0f);
        return harmonics (s.render (1.0), f0, 160);
    };
    auto pure = [] (float wave, int k)                      // o harmonico k da forma perfeita
    {
        if (wave == 4.0f) return std::fabs (std::sin (kPi * k / 3)) / std::sin (kPi / 3) / k;
        if (wave != 2.0f && k % 2 == 0) return 0.0;
        return wave == 1.0f ? 1.0 / (k * k) : 1.0 / k;
    };
    for (float wave : { 1.0f, 2.0f, 3.0f, 4.0f })
    {
        const auto h = run (wave, nullptr);
        for (int k : { 5, 25, 49, 85, 125, 155 })
        {
            INFO ("forma " << wave << ", harmonico " << k);
            CHECK (toDb (h[(size_t) k - 1] / h[0]) == Approx (toDb (pure (wave, k)) + sheen (k * f0) - sheen (f0)).margin (0.15));
        }
    }
    const auto h = run (2, &imported);
    for (int k : { 5, 25, 49, 85, 125 }) { INFO (k); CHECK (toDb (h[(size_t) k - 1] / h[0]) == Approx (toDb (1.0 / k)).margin (0.15)); }
}

TEST_CASE ("Velocity: volume e pan ajustaveis para qualquer som", "[velocity]")
{
    auto p = plain();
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

TEST_CASE ("Presets com o som da 1.5.3: o volume e a frequencia do corte continuam os mesmos", "[presets][carater]")
{
    std::string error;
    auto read = [&] (const std::string& text)
    {
        auto list = readPresets ("ES3 preset\n" + text, error);
        INFO (error);
        REQUIRE_FALSE (list.empty());
        for (const auto& p : list) CHECK (p.patch[P::RetiredCharacter] == 0.0f);                 // nunca mais e gravado de outro jeito
        return list;
    };
    auto hz = [] (const Preset& p, int cut) { return cutoffHz (cutFromKnob (p.patch[cut])); };

    // ate a 1.5.3, o botao em 0,608 cortava em 1353 Hz; agora esse corte fica em 0,400. Quem escreveu em Hz ja disse o corte
    const auto old = read ("format = 3\nname = Antigo\nflt1_cutoff = 800 Hz\nflt2_cutoff = 0.608\n");
    CHECK (old[0].patch[P::Volume] == -3.0f);
    CHECK (hz (old[0], P::Flt1Cut) == Approx (800).epsilon (0.001));
    CHECK (old[0].patch[P::Flt2Cut] == Approx (0.4f).margin (0.001));
    CHECK (hz (old[0], P::Flt2Cut) == Approx (cutoffHz (0.608f)).epsilon (0.001));

    // da 1.5.4 a 1.5.6, o som antigo era uma opcao, escrita depois dos cortes
    for (const char* value : { "1", "ES3 1.5.3" })
    {
        const auto chosen = read (std::string ("format = 5\nname = Escolhido\nflt1_cutoff = 0.608\nflt2_cutoff = 1.5 kHz\nsound_character = ") + value + "\n");
        CHECK (chosen[0].patch[P::Flt1Cut] == Approx (0.4f).margin (0.001));
        CHECK (hz (chosen[0], P::Flt2Cut) == Approx (1500).epsilon (0.001));
        CHECK (chosen[0].unknown.empty());
    }
    for (const char* value : { "0", "Classic" })
        CHECK (read (std::string ("name = De fabrica\nflt1_cutoff = 0.608\nsound_character = ") + value + "\n")[0].patch[P::Flt1Cut] == 0.608f);

    const auto recent = read ("format = 4\nname = Da 1.5.4\nflt1_cutoff = 0.608\nES3 preset\nformat = 5\nname = Novo\n");
    REQUIRE (recent.size() == 2);
    CHECK (recent[0].patch[P::Flt1Cut] == 0.608f);
    CHECK (recent[0].patch[P::Volume] == Patch()[P::Volume]);
    CHECK (recent[1].patch.v == Patch().v);
    CHECK (Patch()[P::Volume] == 0.0f);

    // salvo de novo, o preset convertido abre igual
    const auto again = readPresets (writePreset (old[0], true), error);
    REQUIRE (again.size() == 1);
    CHECK (again[0].patch.v == old[0].patch.v);
}
