// Macros da base do painel, e o padrao do triangulo de mistura, que mudou de lugar na versao 1.5.3.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>

#include "TestTools.h"
#include "params/Macros.h"
#include "presets/Es2Import.h"
#include "presets/Preset.h"

using namespace es3;
using namespace es3::test;
using Catch::Approx;

namespace
{
// Um som com um pouco de tudo o que os macros alcancam.
Patch fullPatch()
{
    Patch p;
    p[P::Osc2Fine] = 4; p[P::Osc3Fine] = -6;
    p[P::Flt1Cut] = 0.5f; p[P::Flt2Cut] = 0.6f; p[P::Flt1Res] = 0.3f; p[P::Flt2Res] = 0.4f;
    for (int e : { 2, 3 })
    {
        p[P::env23 (e, P::EAtkMin)] = 20; p[P::env23 (e, P::EAtkMax)] = 60;
        p[P::env23 (e, P::EDec)] = 400; p[P::env23 (e, P::ESus)] = 0.5f; p[P::env23 (e, P::ERel)] = 200;
    }
    for (int r = 0; r < kNumRouters; ++r) p[P::router (r, P::RTarget)] = 0;
    p[P::router (0, P::RTarget)] = (float) (int) Target::Cutoff1; p[P::router (0, P::RSource)] = (float) (int) Source::Env2; p[P::router (0, P::RInt)] = 0.4f;
    p[P::router (1, P::RTarget)] = (float) (int) Target::Cutoff2; p[P::router (1, P::RSource)] = (float) (int) Source::Lfo1; p[P::router (1, P::RInt)] = -0.7f;
    return p;
}

Patch with (Patch p, int macro, float amount) { p[macro] = amount; applyMacros (p); return p; }
}

TEST_CASE ("Macros: no centro nao mudam nada; fora dele, so os parametros deles", "[macros]")
{
    const auto base = fullPatch();
    REQUIRE_FALSE (hasMacros (base));
    auto same = base;
    applyMacros (same);
    REQUIRE (same.v == base.v);

    std::vector<int> cut { P::Flt1Cut, P::Flt2Cut }, res { P::Flt1Res, P::Flt2Res }, tune { P::Osc2Fine, P::Osc3Fine }, none, mod, attack, decay, sustain, release;
    for (int r = 0; r < kNumRouters; ++r) { mod.push_back (P::router (r, P::RInt)); mod.push_back (P::router (r, P::RViaInt)); }
    for (int e : { 2, 3 })
    {
        attack.push_back (P::env23 (e, P::EAtkMin)); attack.push_back (P::env23 (e, P::EAtkMax));
        decay.push_back (P::env23 (e, P::EDec)); sustain.push_back (P::env23 (e, P::ESus)); release.push_back (P::env23 (e, P::ERel));
    }
    const std::pair<int, std::vector<int>> reach[] { { P::MacroDetune, tune }, { P::MacroWave, none }, { P::MacroCutoff, cut }, { P::MacroReso, res }, { P::MacroMod, mod },
                                                     { P::MacroAttack, attack }, { P::MacroDecay, decay }, { P::MacroSustain, sustain }, { P::MacroRelease, release } };
    REQUIRE (std::size (reach) == (size_t) kNumMacros);
    for (const auto& [macro, allowed] : reach)
        for (float amount : { -1.0f, -0.3f, 0.3f, 1.0f })
        {
            INFO (spec (macro).id << " = " << amount);
            const auto p = with (base, macro, amount);
            REQUIRE (hasMacros (p));
            int moved = 0;
            for (int i = 0; i < kNumParams; ++i)
            {
                INFO (spec (i).id);
                REQUIRE (p[i] == constrain (spec (i), p[i]));
                if (i == macro || p[i] == base[i]) continue;
                REQUIRE (std::find (allowed.begin(), allowed.end(), i) != allowed.end());
                ++moved;
            }
            REQUIRE ((moved > 0) == ! allowed.empty());
        }
}

TEST_CASE ("Macros: sentido e tamanho de cada um", "[macros]")
{
    const auto base = fullPatch();
    CHECK (with (base, P::MacroDetune, 1)[P::Osc2Fine] == Approx (50));                  // 4 + 50, no fim da faixa
    CHECK (with (base, P::MacroDetune, 0.5f)[P::Osc2Fine] == Approx (16.5f));
    CHECK (with (base, P::MacroDetune, 0.5f)[P::Osc3Fine] == Approx (-18.5f));
    CHECK (with (base, P::MacroCutoff, 0.5f)[P::Flt1Cut] == Approx (0.8f));              // tres oitavas acima
    CHECK (with (base, P::MacroCutoff, -1)[P::Flt2Cut] == Approx (0.0f).margin (1e-6));
    CHECK (with (base, P::MacroReso, 1)[P::Flt1Res] == Approx (0.95f));
    CHECK (with (base, P::MacroReso, -1)[P::Flt2Res] == Approx (0.0f).margin (1e-6));
    CHECK (with (base, P::MacroMod, -1)[P::router (0, P::RInt)] == Approx (0.0f).margin (1e-6));
    CHECK (with (base, P::MacroMod, 0.5f)[P::router (0, P::RInt)] == Approx (0.6f));
    CHECK (with (base, P::MacroMod, 1)[P::router (1, P::RInt)] == Approx (-1.0f));
    CHECK (with (base, P::MacroAttack, 0.5f)[P::env23 (3, P::EAtkMin)] > 60.0f);
    CHECK (with (base, P::MacroAttack, -1)[P::env23 (3, P::EAtkMin)] == Approx (0.0f).margin (1e-3));
    CHECK (with (base, P::MacroDecay, 0.5f)[P::env23 (2, P::EDec)] > 1000.0f);
    CHECK (with (base, P::MacroSustain, 1)[P::env23 (3, P::ESus)] == Approx (1.0f));
    CHECK (with (base, P::MacroSustain, -0.5f)[P::env23 (3, P::ESus)] == Approx (0.25f));
    CHECK (with (base, P::MacroRelease, -0.5f)[P::env23 (3, P::ERel)] < 60.0f);

    CHECK (valueToText (P::MacroCutoff, 0.0f) == "0%");
    CHECK (valueToText (P::MacroCutoff, -0.004f) == "0%");
    CHECK (valueToText (P::MacroCutoff, 0.35f) == "+35%");
    CHECK (valueToText (P::MacroCutoff, -1.0f) == "-100%");
    float v = 0;
    REQUIRE (textToValue (P::MacroCutoff, "-40 %", v));
    CHECK (v == Approx (-0.4f));
}

TEST_CASE ("Macros: o motor os ouve sem mudar o som quando estao no centro", "[macros]")
{
    auto p = plainPatch();
    p[P::FltOn] = 1; p[P::FltSeries] = 1; p[P::Flt1Cut] = 0.5f; p[P::Flt2Cut] = 0.5f;
    for (int r = 0; r < kNumRouters; ++r) p[P::router (r, P::RTarget)] = 0;
    auto play = [] (const Patch& q) { return playNote (q, 45, 0.5); };
    auto brightness = [] (const Audio& a) { return toneAmplitude (a.left, a.fs, 110 * 12, 8000, 12000) / toneAmplitude (a.left, a.fs, 110, 8000, 12000); };
    const auto base = play (p);
    auto cut = p;
    cut[P::MacroCutoff] = 0.5f;
    CHECK (brightness (play (cut)) > 4 * brightness (base));
    cut[P::MacroCutoff] = -0.5f;
    CHECK (brightness (play (cut)) < 0.5 * brightness (base));

    // Wave: o mesmo que uma linha do Router com OscWaves e a fonte Max
    auto pulse = p;
    pulse[P::FltOn] = 0; pulse[P::Osc1Wave] = 5;
    auto macro = pulse, routed = pulse;
    macro[P::MacroWave] = 0.4f;
    routed[P::router (3, P::RTarget)] = (float) (int) Target::OscWaves;
    routed[P::router (3, P::RSource)] = (float) (int) Source::Max;
    routed[P::router (3, P::RInt)] = 0.4f;
    const auto a = play (macro), b = play (routed), c = play (pulse);
    CHECK (a.left == b.left);
    CHECK (a.left != c.left);
}

TEST_CASE ("Macros: ficam no preset e seguem somados na gravacao em .pst", "[macros][presets]")
{
    Preset a;
    a.name = "Macros";
    a.patch = fullPatch();
    for (int i = 0; i < kNumMacros; ++i) a.patch[P::MacroDetune + i] = 0.1f * (float) (i + 1) - 0.45f;
    std::string error;
    const auto back = readPresets (writePreset (a), error);
    REQUIRE (error.empty());
    REQUIRE (back.size() == 1);
    for (int i = 0; i < kNumParams; ++i) { INFO (spec (i).id); CHECK (back[0].patch[i] == Approx (a.patch[i]).margin (1e-4)); }

    std::vector<std::string> notes;
    const auto bytes = exportEs2 (a, notes);
    PstFile file;
    Es2Import import;
    REQUIRE (readPst (bytes.data(), bytes.size(), file, error));
    REQUIRE (convertEs2 (file, "Macros", import, error));
    REQUIRE (notes.size() == 1);
    auto expected = a.patch;
    applyMacros (expected);
    for (int i : { (int) P::Flt1Cut, (int) P::Flt2Res, (int) P::Osc2Fine, (int) P::Env3Sus, (int) P::Env3Rel, (int) P::Env2Dec, P::router (0, P::RInt), P::router (1, P::RInt) })
    {
        INFO (spec (i).id);
        CHECK (toNormalised (spec (i), import.preset.patch[i]) == Approx (toNormalised (spec (i), expected[i])).margin (0.003));
    }
    CHECK (import.preset.patch.i (P::router (2, P::RTarget)) == (int) Target::OscWaves);              // o Wave ocupou a primeira linha livre
    CHECK (import.preset.patch[P::router (2, P::RInt)] == Approx (a.patch[P::MacroWave]).margin (0.002));
}

TEST_CASE ("Triangulo de mistura: o padrao e o centro, e os presets antigos continuam no oscilador 1", "[presets]")
{
    const Patch fresh;
    CHECK (fresh[P::point (0, P::PtMixX)] == Approx (2.0f / 3));
    CHECK (fresh[P::point (0, P::PtMixY)] == Approx (0.5f));

    std::string error;
    const auto old = readPresets ("ES3 preset\nformat = 2\nname = Antigo\nvp2_mix_y = 0.25\n", error);
    REQUIRE (old.size() == 1);
    CHECK (old[0].patch[P::point (0, P::PtMixX)] == 1.0f);
    CHECK (old[0].patch[P::point (0, P::PtMixY)] == 1.0f);
    CHECK (old[0].patch[P::point (1, P::PtMixY)] == 0.25f);
    const auto recent = readPresets ("ES3 preset\nformat = 3\nname = Novo\n", error);
    REQUIRE (recent.size() == 1);
    CHECK (recent[0].patch.v == fresh.v);

    // os tres osciladores com o mesmo peso
    auto p = plainPatch();
    p[P::Osc2Wave] = p[P::Osc3Wave] = 5; p[P::Osc1Wave] = 2;                             // tres dentes de serra
    p[P::Osc2Coarse] = 7; p[P::Osc3Coarse] = 16;
    p[P::point (0, P::PtMixX)] = fresh[P::point (0, P::PtMixX)];
    p[P::point (0, P::PtMixY)] = fresh[P::point (0, P::PtMixY)];
    const auto a = playNote (p, 57, 0.6);
    const double one = toneAmplitude (a.left, a.fs, 220, 6000, 20000), two = toneAmplitude (a.left, a.fs, 220 * std::exp2 (7 / 12.0), 6000, 20000), three = toneAmplitude (a.left, a.fs, 220 * std::exp2 (16 / 12.0), 6000, 20000);
    CHECK (std::fabs (toDb (two / one)) < 0.5);
    CHECK (std::fabs (toDb (three / one)) < 0.5);
}
