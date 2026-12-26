// Parte 3: osciladores, sync, modulacao em anel, FM, ruido e triangulo de mistura.
// Os valores marcados com "gravacao" foram medidos nas gravacoes de referencia do ES2 (docs/OSCILADORES.md).
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "TestTools.h"

using namespace es3;
using namespace es3::test;
using Catch::Approx;

namespace
{
constexpr float kDigi = 0, kSpecial = 1, kSyncSaw = 2, kSyncSquare = 3, kTri23 = 4, kSaw23 = 5, kPulse23 = 6;
constexpr float kTri1 = 1, kSaw1 = 2, kSquare1 = 3, kPulse1 = 4, kSine1 = 5;

// so o oscilador pedido, no vertice correspondente do triangulo
Patch only (int osc, float wave)
{
    auto p = plainPatch();
    p[P::osc (osc, P::OWave)] = wave;
    const float x[] = { 1.0f, 0.0f, 1.0f }, y[] = { 1.0f, 0.5f, 0.0f };
    p[P::point (0, P::PtMixX)] = x[osc];
    p[P::point (0, P::PtMixY)] = y[osc];
    return p;
}

std::vector<double> harmonics (const Audio& a, double f0, int count)
{
    std::vector<double> h;
    for (int k = 1; k <= count; ++k) h.push_back (toneAmplitude (a.left, a.fs, k * f0, 4800, 38400));
    return h;
}

double sincSquaredDb (double f, double fs)
{
    const double x = kPi * f / fs;
    return 2.0 * toDb (std::sin (x) / x);
}
}

TEST_CASE ("Dente de serra: harmonicos em 1/k, com o brilho de cada ajuste de Aliasing", "[osciladores]")
{
    const double f0 = noteToHz (57);
    auto brightness = [&] (int osc, float aliasing, int k)          // nivel do harmonico k, em dB, em relacao a 1/k
    {
        auto p = only (osc, osc == 0 ? kSaw1 : kSaw23);
        p[P::Aliasing] = aliasing;
        const auto a = playNote (p, 57, 0.95);
        return toDb (toneAmplitude (a.left, a.fs, k * f0, 4800, 38400) / toneAmplitude (a.left, a.fs, f0, 4800, 38400) * k) - sheen (k * f0) + sheen (f0);
    };
    for (int osc : { 0, 1, 2 })
        for (int k : { 2, 5, 20, 45, 65, 85 })
        {
            INFO ("oscilador " << osc + 1 << " harmonico " << k);
            REQUIRE (brightness (osc, 0.0f, k) == Approx (0.0).margin (0.05));                       // 0%: 1/k exato
            // 50%: correcao de dois pontos (sinc ao quadrado) com 60% do que ela tira devolvido
            REQUIRE (brightness (osc, 0.5f, k) == Approx (toDb (0.6 + 0.4 * std::pow (10.0, sincSquaredDb (k * f0, 48000) / 20))).margin (0.45));
        }

    // 30%: a borda medida nas gravacoes do ES2, com cerca de 1 dB a mais entre 0,25 e 0,4 da taxa de amostragem
    REQUIRE (brightness (0, 0.3f, 65) == Approx (1.2).margin (0.3));
    REQUIRE (brightness (0, 0.3f, 20) == Approx (0.2).margin (0.3));
    // acima de 65% os agudos passam do natural
    REQUIRE (brightness (0, 1.0f, 65) > brightness (0, 0.65f, 65) + 1.0);
}

TEST_CASE ("Dente de serra e descendente, como nas gravacoes", "[osciladores]")
{
    const auto a = playNote (only (0, kSaw1), 48, 0.2);
    int up = 0, down = 0;
    for (size_t i = 2000; i < a.size(); ++i)
    {
        const float d = a.left[i] - a.left[i - 1];
        up += d > 0.05f ? 1 : 0;           // o salto
        down += d < 0.0f ? 1 : 0;          // a rampa
    }
    REQUIRE (up > 0);
    REQUIRE (down > up * 50);
}

TEST_CASE ("Quadrada tem so harmonicos impares; o pulso do oscilador 1 tem largura de 1/3 (gravacao)", "[osciladores]")
{
    const double f0 = noteToHz (57);
    const auto square = harmonics (playNote (only (0, kSquare1), 57, 0.95), f0, 20);
    auto pure = [f0] (double level, int k) { return toDb (level) + sheen (k * f0) - sheen (f0); };
    for (int k = 2; k <= 20; k += 2) REQUIRE (toDb (square[(size_t) k - 1] / square[0]) < -70);
    for (int k = 3; k <= 15; k += 2) REQUIRE (toDb (square[(size_t) k - 1] / square[0]) == Approx (pure (1.0 / k, k)).margin (0.3));

    const auto pulse = harmonics (playNote (only (0, kPulse1), 57, 0.95), f0, 12);
    for (int k : { 3, 6, 9, 12 }) REQUIRE (toDb (pulse[(size_t) k - 1] / pulse[0]) < -60);
    REQUIRE (toDb (pulse[1] / pulse[0]) == Approx (pure (0.5, 2)).margin (0.1));      // |sen(2pi/3)|/2 : |sen(pi/3)|
}

TEST_CASE ("Triangulo cai com 1/k2 e a senoide e pura sem Aliasing", "[osciladores]")
{
    const double f0 = noteToHz (57);
    for (int osc : { 0, 2 })
    {
        const auto tri = harmonics (playNote (only (osc, osc == 0 ? kTri1 : kTri23), 57, 0.95), f0, 9);
        for (int k : { 3, 5, 7, 9 }) REQUIRE (toDb (tri[(size_t) k - 1] / tri[0]) == Approx (toDb (1.0 / (k * k)) + sheen (k * f0) - sheen (f0)).margin (0.2));
        for (int k : { 2, 4, 6, 8 }) REQUIRE (toDb (tri[(size_t) k - 1] / tri[0]) < -80);
    }
    auto p = only (0, kSine1);
    p[P::Aliasing] = 0;
    const auto sine = harmonics (playNote (p, 57, 0.95), f0, 8);
    for (int k = 2; k <= 8; ++k) REQUIRE (toDb (sine[(size_t) k - 1] / sine[0]) < -100);
}

TEST_CASE ("Niveis relativos das formas seguem as gravacoes", "[osciladores]")
{
    auto level = [] (const Patch& p) { const auto a = playNote (p, 45, 0.5); return rms (a.left, 4800); };
    const double saw = level (only (0, kSaw1));
    REQUIRE (saw / level (only (0, kSquare1)) == Approx (0.577).margin (0.01));               // gravacao: 0,55 a 0,58
    REQUIRE (level (only (0, kSine1)) / saw == Approx (0.77 * 0.7071 / 0.5774).margin (0.02)); // pico da senoide: 0,77
    REQUIRE (level (only (2, kSpecial)) / saw == Approx (0.31 / 0.577).margin (0.03));         // ruido: 0,31 eficaz
}

TEST_CASE ("Ruido branco e plano; Osc3Wave escurece ou clareia", "[osciladores][ruido]")
{
    auto bands = [] (float colour)
    {
        auto p = only (2, kSpecial);
        p[P::router (5, P::RTarget)] = (float) (int) Target::Osc3Wave;
        p[P::router (5, P::RSource)] = (float) (int) Source::Max;
        p[P::router (5, P::RInt)] = colour;
        const auto a = playNote (p, 60, 6.0);
        const size_t n = 16384;
        double low = 0, high = 0;
        for (size_t from = 4800; from + n < a.size(); from += n)
        {
            const auto s = powerSpectrum (a.left, from, n);
            auto band = [&] (double lo, double hi) { double e = 0; int c = 0; for (size_t i = 0; i < s.size(); ++i) { const double f = i * 48000.0 / n; if (f >= lo && f < hi) { e += s[i]; ++c; } } return e / c; };
            low += band (100, 400); high += band (6000, 14000);
        }
        return 10 * std::log10 (high / low);
    };
    REQUIRE (bands (0.0f) == Approx (0.0).margin (0.8));
    REQUIRE (bands (-0.6f) < -20.0);          // passa-baixas
    REQUIRE (bands (0.8f) > 15.0);            // passa-altas
}

TEST_CASE ("Aliasing: 0% e limpo e cada passo do controle acrescenta mais", "[osciladores][aliasing]")
{
    for (float wave : { kSaw1, kSquare1, kTri1 })
        for (int note : { 61, 73, 85, 97 })
        {
            auto residue = [&] (float amount)
            {
                auto p = only (0, wave);
                p[P::Aliasing] = amount;
                const auto a = playNote (p, note, 1.6);
                return inharmonicDb (a.left, a.fs, noteToHz (note), 4800, 65536);
            };
            const double clean = residue (0.0f), low = residue (0.3f), standard = residue (0.5f), high = residue (0.75f), most = residue (1.0f);
            INFO ("forma " << wave << ", nota " << note << ": " << clean << " / " << low << " / " << standard << " / " << high << " / " << most << " dB");
            REQUIRE (clean < -85.0);
            REQUIRE (clean < low);
            REQUIRE (low < standard - 4.0);
            REQUIRE (standard < high - 3.0);
            REQUIRE (high < most - 1.5);
            if (wave == kTri1) continue;        // os harmonicos do triangulo caem depressa: sobra pouco para dobrar
            REQUIRE (standard > -36.0);         // presente no ajuste padrao
            REQUIRE (standard < -18.0);
        }
}

TEST_CASE ("Aliasing: a senoide tambem ganha harmonicos, nas tres qualidades e nas duas formas de escolhe-la", "[osciladores][aliasing]")
{
    for (int source : { 0, 1 })             // senoide do oscilador 1; Digiwave "sine" no oscilador 2
        for (auto quality : { Quality::Draft, Quality::Default, Quality::HQ })
            for (int note : { 49, 61, 73, 85, 97 })
            {
                auto residue = [&] (float amount)
                {
                    auto p = only (source, source == 0 ? kSine1 : kDigi);
                    if (source == 0) p[P::osc (1, P::OOn)] = p[P::osc (2, P::OOn)] = 0;
                    p[P::Aliasing] = amount;
                    Session s (p);
                    s.engine.setQuality (quality);
                    s.engine.reset();
                    s.engine.noteOn (note, 1.0f);
                    const auto a = s.render (1.6);
                    return inharmonicDb (a.left, a.fs, noteToHz (note), 4800, 65536);
                };
                const double clean = residue (0.0f), low = residue (0.3f), standard = residue (0.5f), high = residue (0.75f), most = residue (1.0f);
                INFO ("fonte " << source << ", nota " << note << ": " << clean << " / " << low << " / " << standard << " / " << high << " / " << most << " dB");
                REQUIRE (clean < -85.0);
                REQUIRE (clean < low - 10.0);
                REQUIRE (low < standard - 10.0);
                REQUIRE (standard < high - 5.0);
                REQUIRE (high < most - 3.0);
                REQUIRE (standard > -56.0);         // visivel no ajuste padrao, sem encobrir a nota
                REQUIRE (standard < -34.0);
                REQUIRE (most < -20.0);
            }
}

TEST_CASE ("Aliasing: os graves abaixo da nota existem, mas ficam discretos", "[osciladores][aliasing]")
{
    // o que um oscilador sem este cuidado criaria (como na versao 1.0.0): sobe 6 dB por oitava e com o controle
    auto untreated = [] (int note, float amount) { return -39.0 + 0.5 * (note - 72) + (amount <= 0.5f ? 0.0 : (amount - 0.5) * 20.0); };
    for (float wave : { kSaw1, kSquare1 })
        for (int note : { 48, 60, 72, 84, 96 })
            for (float amount : { 0.0f, 0.5f, 0.8f, 1.0f })
            {
                auto p = only (0, wave);
                p[P::Aliasing] = amount;
                const auto a = playNote (p, note, 1.6);
                const size_t n = 65536;
                const auto s = powerSpectrum (a.left, 4800, n);
                double below = 0, tone = 0;
                for (size_t i = 1; i < s.size(); ++i)
                {
                    const double f = (double) i * a.fs / (double) n, f0 = noteToHz (note);
                    if (std::fabs (f - f0) < 4.0) tone += s[i];
                    else if (f > 15.0 && f < f0 - 4.0) below += s[i];
                }
                const double level = 10 * std::log10 (below / tone);
                INFO ("forma " << wave << ", nota " << note << ", aliasing " << amount << ": " << level << " dB");
                if (amount == 0.0f) { REQUIRE (level < -80.0); continue; }
                REQUIRE (level < untreated (note, amount) - 6.0);
                REQUIRE (level > untreated (note, amount) - 18.0);
            }
}

TEST_CASE ("Sync: o oscilador 2 reinicia no ciclo do oscilador 1", "[osciladores][sync]")
{
    const double f0 = noteToHz (45);
    for (float wave : { kSyncSaw, kSyncSquare })
        for (int osc : { 1, 2 })
        {
            auto p = only (osc, wave);
            p[P::osc (osc, P::OCoarse)] = 19;       // bem acima do mestre, sem relacao inteira
            p[P::osc (osc, P::OFine)] = 33;
            p[P::Aliasing] = 0;
            const auto a = playNote (p, 45, 1.6);
            INFO ("oscilador " << osc + 1 << " forma " << wave);
            REQUIRE (inharmonicDb (a.left, a.fs, f0, 4800, 65536) < -45.0);       // tudo e harmonico do mestre
            // formante na afinacao do escravo: o harmonico mais forte fica perto da relacao de frequencias
            const auto h = harmonics (a, f0, 8);
            const size_t strongest = (size_t) (std::max_element (h.begin(), h.end()) - h.begin()) + 1;
            REQUIRE (strongest >= 2);
            REQUIRE (strongest <= 4);
        }
}

TEST_CASE ("Ring: produto do oscilador 1 pela quadrada do oscilador 2", "[osciladores][ring]")
{
    auto p = only (1, kSpecial);
    p[P::Aliasing] = 0;
    p[P::Osc1Wave] = kSine1;
    p[P::Osc2Coarse] = 17;
    const double f1 = noteToHz (57), f2 = noteToHz (74);
    const auto a = playNote (p, 57, 0.95);
    auto amp = [&] (double f) { return toneAmplitude (a.left, a.fs, f, 4800, 38400); };
    const double lower = amp (f2 - f1), upper = amp (f2 + f1);
    REQUIRE (toDb (lower / upper) == Approx (0.0).margin (0.3));       // bandas laterais simetricas
    REQUIRE (toDb (amp (f2) / upper) < -60);                            // portadora suprimida
    REQUIRE (toDb (amp (f1) / upper) < -60);
    REQUIRE (toDb (amp (3 * f2 + f1) / upper) == Approx (toDb (1.0 / 3)).margin (0.3));

    p[P::Osc1On] = 0;                                                   // sem oscilador 1 nao ha produto
    REQUIRE (peak (playNote (p, 57, 0.3).left) < 1e-6);
}

TEST_CASE ("FM linear do oscilador 1 pelo 2 segue as funcoes de Bessel", "[osciladores][fm]")
{
    auto p = only (0, kSine1);
    p[P::Aliasing] = 0;
    p[P::Osc1Wave] = 5 + 6 * 0.35f;       // indice: 8 * 0,35^2 * amplitude do modulador * f1/f2
    p[P::Osc2Wave] = kDigi;               // Digiwave 1 = senoide
    p[P::Osc2Coarse] = 12;
    const double f1 = noteToHz (57), f2 = 2 * f1, amplitude = std::sqrt (0.5);
    const double index = 8 * 0.35 * 0.35 * amplitude * f1 / f2;
    const auto a = playNote (p, 57, 0.95);
    auto amp = [&] (double f) { return toneAmplitude (a.left, a.fs, f, 4800, 38400); };
    // f1 - f2 = -f1 cai sobre a propria portadora; compara as bandas isoladas f1 + n*f2
    auto bessel = [] (int n, double x) { double s = 0; for (int i = 0; i < 2000; ++i) { const double t = kPi * (i + 0.5) / 2000; s += std::cos (n * t - x * std::sin (t)); } return s / 2000; };
    // componente em (2n+1) f1 soma J_n com J_-(n+1) (fases do inicio "soft": ambos osciladores em zero)
    const double third = std::fabs (bessel (1, index)), fifth = std::fabs (bessel (2, index));
    REQUIRE (toDb (amp (5 * f1) / amp (3 * f1)) == Approx (toDb (fifth / third)).margin (3.0));
    REQUIRE (toDb (amp (3 * f1) / amp (f1)) > -25.0);

    // sem FM, o oscilador 1 continua puro mesmo com o oscilador 2 ligado
    p[P::Osc1Wave] = 5;
    const auto pure = playNote (p, 57, 0.95);
    REQUIRE (toDb (toneAmplitude (pure.left, pure.fs, 3 * f1, 4800, 38400) / toneAmplitude (pure.left, pure.fs, f1, 4800, 38400)) < -100);
}

TEST_CASE ("Mais FM espalha mais o espectro, sem deslocar a afinacao", "[osciladores][fm]")
{
    double previous = -200;
    for (float f : { 0.1f, 0.3f, 0.6f, 1.0f })
    {
        auto p = only (0, 5 + 6 * f);
        p[P::Osc2Wave] = kDigi;
        p[P::Osc2Coarse] = 12;
        const auto a = playNote (p, 45, 1.6);
        const double f0 = noteToHz (45);
        const auto h = harmonics (a, f0, 25);
        double upper = 0, all = 0;
        for (size_t k = 0; k < h.size(); ++k) { all += h[k] * h[k]; if (k >= 2) upper += h[k] * h[k]; }
        const double ratio = 10 * std::log10 (upper / all);
        INFO ("FM " << f);
        REQUIRE (ratio > previous - 0.5);
        previous = ratio;
        REQUIRE (inharmonicDb (a.left, a.fs, f0, 4800, 65536) < -40);
    }
}

TEST_CASE ("Largura de pulso: 50% ate um pulso muito fino, sem nivel continuo", "[osciladores][pwm]")
{
    double previous = 1e9;
    for (float v : { 0.0f, 0.3f, 0.6f, 0.9f, 1.0f })
    {
        const auto a = playNote (only (1, kPulse23 + 5 * v), 45, 0.6);
        const double level = rms (a.left, 4800);
        INFO ("posicao " << v);
        REQUIRE (level < previous);               // pulsos finos soam mais baixos (descrito no manual)
        previous = level;
        double mean = 0;
        const size_t period = (size_t) std::lround (48000 / noteToHz (45) * 40);
        for (size_t i = 4800; i < 4800 + period; ++i) mean += a.left[i];
        REQUIRE (std::fabs (mean / (double) period) < 0.004);
    }
}

TEST_CASE ("Triangulo de mistura: vertices, lados e centro", "[osciladores][mix]")
{
    auto p = plainPatch();
    p[P::Osc1Wave] = kSine1;
    p[P::Osc2Wave] = kDigi; p[P::Osc2Coarse] = 7;
    p[P::Osc3Wave] = kDigi; p[P::Osc3Coarse] = 16;
    auto levels = [&] (float x, float y)
    {
        p[P::point (0, P::PtMixX)] = x; p[P::point (0, P::PtMixY)] = y;
        const auto a = playNote (p, 57, 0.95);
        std::array<double, 3> v {};
        const double digi = 0.88 * std::sqrt (2.0), unit[] = { 0.77, digi, digi };     // Digiwaves: volume medio 0,88
        for (int i = 0; i < 3; ++i) v[(size_t) i] = toneAmplitude (a.left, a.fs, noteToHz (57 + p[P::osc (i, P::OCoarse)]), 4800, 38400) / unit[i] / 0.30;
        return v;
    };
    auto check = [] (const std::array<double, 3>& v, double a, double b, double c)
    {
        REQUIRE (v[0] == Approx (a).margin (0.004));
        REQUIRE (v[1] == Approx (b).margin (0.004));
        REQUIRE (v[2] == Approx (c).margin (0.004));
    };
    check (levels (1, 1), 1, 0, 0);
    check (levels (0, 0.5f), 0, 1, 0);
    check (levels (1, 0), 0, 0, 1);
    check (levels (1, 0.5f), 0.5, 0, 0.5);              // no lado 1-3 o oscilador 2 fica mudo
    check (levels (0.5f, 0.75f), 0.5, 0.5, 0);          // no lado 1-2 o oscilador 3 fica mudo
    check (levels (2.0f / 3, 0.5f), 1.0 / 3, 1.0 / 3, 1.0 / 3);
}

TEST_CASE ("Osc Start: free varia a cada nota; soft comeca em zero; hard comeca no maximo", "[osciladores][inicio]")
{
    auto firstSamples = [] (OscStart mode, float wave)
    {
        auto p = only (0, wave);
        p[P::OscStart] = (float) (int) mode;
        Session s (p);
        std::vector<Audio> notes;
        for (int i = 0; i < 4; ++i)
        {
            s.engine.noteOn (45, 1.0f);
            notes.push_back (s.render (0.08));
            s.engine.noteOff (45);
            s.render (0.1);
        }
        return notes;
    };
    for (float wave : { kSaw1, kTri1, kSine1 })
    {
        const auto free = firstSamples (OscStart::Free, wave), soft = firstSamples (OscStart::Soft, wave), hard = firstSamples (OscStart::Hard, wave);
        INFO ("forma " << wave);
        REQUIRE (std::fabs (free[0].left[400] - free[1].left[400]) + std::fabs (free[1].left[400] - free[2].left[400]) > 0.01);
        for (int i = 1; i < 4; ++i)
        {
            REQUIRE (soft[(size_t) i].left[400] == Approx (soft[0].left[400]).margin (1e-5));       // sempre igual
            REQUIRE (hard[(size_t) i].left[400] == Approx (hard[0].left[400]).margin (1e-5));
        }
        const double top = wave == kSine1 ? 0.77 * 0.30 : 0.30;
        REQUIRE (std::fabs (soft[0].left[18]) < 0.3 * top);       // 18 amostras depois do cruzamento por zero
        REQUIRE (hard[0].left[18] > 0.75 * top);
    }
}

TEST_CASE ("Osc Start: soft e limpo, free estala um pouco e hard estala forte", "[osciladores][inicio]")
{
    // energia acima de 2 kHz nos dois primeiros milissegundos da nota
    auto click = [] (OscStart mode, float wave, bool filter, float attack, Quality quality)
    {
        auto p = only (0, wave);
        p[P::OscStart] = (float) (int) mode;
        p[P::Aliasing] = 0;
        p[P::FltOn] = filter ? 1.0f : 0.0f;
        p[P::Flt1Cut] = p[P::Flt2Cut] = 0.45f;                          // bem abaixo do que se ouve como clique
        p[P::Env3AtkMin] = p[P::Env3AtkMax] = attack;
        Session s (p);
        s.engine.setQuality (quality);
        s.engine.reset();
        double energy = 0.0;
        const int notes = 16;
        for (int n = 0; n < notes; ++n)
        {
            s.engine.noteOn (45, 1.0f);
            auto x = s.render (0.1).left;
            s.engine.noteOff (45);
            s.render (0.25);
            x.insert (x.begin(), 32, 0.0f);
            const double c = 1.0 - std::exp (-2.0 * kPi * 2000.0 / 48000.0);
            for (int pole = 0; pole < 4; ++pole) { double low = 0; for (auto& v : x) { low += (v - low) * c; v = (float) (v - low); } }
            const double r = rms (x, 32, 96);
            energy += r * r / notes;
        }
        return 10.0 * std::log10 (energy + 1.0e-14);
    };
    for (auto quality : { Quality::Draft, Quality::Default, Quality::HQ })
        for (float wave : { kSine1, kTri1, kSaw1 })
            for (bool filter : { false, true })
            {
                const double soft = click (OscStart::Soft, wave, filter, 0, quality), free = click (OscStart::Free, wave, filter, 0, quality), hard = click (OscStart::Hard, wave, filter, 0, quality);
                INFO ("forma " << wave << (filter ? " filtrada" : "") << ", qualidade " << (int) quality << ": soft " << soft << ", free " << free << ", hard " << hard << " dB");
                REQUIRE (soft < -60.0);
                REQUIRE (free > soft + 10.0);
                REQUIRE (hard > -40.0);
                REQUIRE (hard > free + 3.0);
                // um ataque lento no ENV 3 esconde o clique, como no ES2
                REQUIRE (click (OscStart::Hard, wave, filter, 20.0f, quality) < hard - 12.0);
            }
}

TEST_CASE ("Ondas basicas importadas tomam o lugar das do ES3, e so delas", "[osciladores][ondas]")
{
    const double f0 = noteToHz (57);
    // uma onda bem diferente para cada forma, com volume e fase quaisquer: o ES3 ajusta os dois
    BasicWaves::Sources sources;
    for (int w = 0; w < kNumBasicWaves; ++w)
    {
        auto& s = sources[(size_t) w];
        s.name = "onda";
        s.harmonics = 32;
        for (int k = 1; k <= 32; ++k) s.s[(size_t) k] = 0.02 * std::pow (k, -1.0) * (k % (w + 2) == 0 ? 0.0 : 1.0) * std::cos (0.4 * k), s.c[(size_t) k] = 0.02 * std::pow (k, -1.0) * (k % (w + 2) == 0 ? 0.0 : 1.0) * std::sin (0.4 * k);
    }
    const BasicWaves waves (sources);
    auto play = [&] (const Patch& p, const BasicWaves* use, int note = 57)
    {
        Session s (p);
        s.engine.setBasicWaves (use);
        s.engine.reset();
        s.engine.noteOn (note, 1.0f);
        return s.render (0.95);
    };
    struct Case { int osc; float wave; BasicWave which; };
    for (const auto& c : { Case { 0, kSine1, BasicWave::Sine }, Case { 0, kTri1, BasicWave::Triangle }, Case { 0, kSaw1, BasicWave::Saw }, Case { 0, kSquare1, BasicWave::Square },
                           Case { 0, kPulse1, BasicWave::Pulse }, Case { 1, kTri23, BasicWave::Triangle }, Case { 1, kSaw23, BasicWave::Saw }, Case { 2, kPulse23, BasicWave::Square } })
    {
        auto p = only (c.osc, c.wave);
        p[P::Aliasing] = 0;
        const auto own = play (p, nullptr), other = play (p, &waves);
        const auto h = harmonics (other, f0, 24);
        INFO ("oscilador " << c.osc + 1 << ", forma " << c.wave);
        const int gap = (int) c.which + 2;
        for (int k = 2; k <= 24; ++k)
        {
            INFO ("harmonico " << k);
            if (k % gap == 0) REQUIRE (toDb (h[(size_t) k - 1] / h[0]) < -55.0);
            else REQUIRE (toDb (h[(size_t) k - 1] / h[0]) == Approx (toDb (1.0 / k)).margin (0.25));
        }
        REQUIRE (toDb (rms (other.left, 4800) / rms (own.left, 4800)) == Approx (0.0).margin (0.6));        // mesmo volume
        REQUIRE (inharmonicDb (other.left, other.fs, f0, 4800, 32768) < -60.0);
    }

    // uma onda igual a do ES3 so perde o brilho, que e dele; as formas que nao foram importadas nao mudam em nada
    BasicWaves::Sources same;
    same[(size_t) BasicWave::Saw].name = "saw";
    same[(size_t) BasicWave::Saw].harmonics = 128;
    for (int k = 1; k <= kDigiHarmonics; ++k) same[(size_t) BasicWave::Saw].s[(size_t) k] = 1.0 / k;
    const BasicWaves saw (same);
    for (float wave : { kSaw1, kSquare1, kSine1, kTri1, kPulse1 })
        for (int note : { 24, 57, 100 })
        {
            const auto p = only (0, wave);
            const auto a = play (p, nullptr, note), b = play (p, &saw, note);
            INFO ("forma " << wave << ", nota " << note);
            if (wave != kSaw1) { REQUIRE (a.left == b.left); continue; }
            const double f = noteToHz (note);
            const auto x = harmonics (a, f, 24), y = harmonics (b, f, 24);
            for (int k = 1; k * f < 20000 && k <= 24; ++k)
            {
                INFO ("harmonico " << k);
                REQUIRE (toDb (x[(size_t) k - 1] / y[(size_t) k - 1]) == Approx (sheen (k * f)).margin (0.35));
            }
        }

    // com sync e com a largura de pulso modulada, nada estala nem passa do volume normal
    for (float wave : { kSyncSaw, kSyncSquare, kPulse23 + 2.0f })
    {
        auto p = only (1, wave);
        p[P::Osc2Coarse] = 19; p[P::Osc2Fine] = 33;
        const auto a = play (p, &waves);
        REQUIRE (allFinite (a.left));
        REQUIRE (peak (a.left) < 1.3);
    }
}

TEST_CASE ("Osciladores iguais mantem a relacao de fase e se somam", "[osciladores][fase]")
{
    auto p = plainPatch();
    p[P::Osc1Wave] = kSaw1; p[P::Osc2Wave] = kSaw23; p[P::Osc3Wave] = kSaw23;
    const double one = rms (playNote (only (0, kSaw1), 45, 0.4).left, 4800);
    p[P::point (0, P::PtMixX)] = 2.0f / 3; p[P::point (0, P::PtMixY)] = 0.5f;
    REQUIRE (rms (playNote (p, 45, 0.4).left, 4800) == Approx (one).epsilon (0.01));
}

TEST_CASE ("Digiwaves: 100 formas distintas, sem aliasing audivel e com transicao entre vizinhas", "[osciladores][digiwaves]")
{
    const double f0 = noteToHz (69);
    for (int w = 1; w <= kNumDigiwaves; w += 9)
    {
        auto p = only (0, kDigi);
        p[P::Osc1Digi] = (float) w;
        p[P::Aliasing] = 0;
        const auto a = playNote (p, 69, 1.6);
        INFO ("onda " << w << " " << digiwaveNames()[(size_t) w - 1]);
        REQUIRE (peak (a.left) > 0.05);
        REQUIRE (inharmonicDb (a.left, a.fs, f0, 4800, 65536) < -50);
    }

    // Osc1Wave percorre a lista; no meio do caminho entre duas ondas ha uma mistura das duas
    const auto& bank = DigiwaveBank::native();
    REQUIRE (bank.sample (0, 0, 0.25) == Approx (0.88 * std::sqrt (2.0)).margin (0.01));
    auto p = only (0, kDigi);
    p[P::Osc1Digi] = 1;
    p[P::router (5, P::RTarget)] = (float) (int) Target::Osc1Wave;
    p[P::router (5, P::RSource)] = (float) (int) Source::Max;
    p[P::router (5, P::RInt)] = 1.0f;       // fim da lista
    auto q = only (0, kDigi);
    q[P::Osc1Digi] = 100;
    REQUIRE (rms (playNote (p, 60, 0.3).left, 4800) == Approx (rms (playNote (q, 60, 0.3).left, 4800)).epsilon (0.001));
}

TEST_CASE ("Frequencias extremas nao desestabilizam os osciladores", "[osciladores][estabilidade]")
{
    for (int note : { 0, 127 })
        for (float coarse : { -36.0f, 36.0f })
            for (float w1 : { 0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 11.0f })
            {
                auto p = plainPatch();
                p[P::Osc1Wave] = w1;
                for (int o = 1; o < 3; ++o) p[P::osc (o, P::OWave)] = w1 > 6 ? 11.0f : w1;
                for (int o = 0; o < 3; ++o) p[P::osc (o, P::OCoarse)] = coarse;
                p[P::point (0, P::PtMixX)] = 0.66f; p[P::point (0, P::PtMixY)] = 0.5f;
                const auto a = playNote (p, note, 0.1, 44100);
                REQUIRE (allFinite (a.left));
                REQUIRE (peak (a.left) < 1.5);
            }
}
