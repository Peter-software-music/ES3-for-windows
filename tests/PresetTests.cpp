// Presets em texto, leitor .pst e botao RND.
#include <cstring>
#include <set>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "TestTools.h"
#include "presets/Preset.h"
#include "presets/PstReader.h"
#include "presets/Randomise.h"

using namespace es3;
using namespace es3::test;

TEST_CASE ("Preset: gravar e ler devolve exatamente os mesmos valores", "[presets]")
{
    Random rng (5);
    Preset p;
    p.name = "Teste \xC3\xA7\xC3\xA3o"; p.category = "Baixos"; p.author = "ES3"; p.comment = "linha 1\nlinha 2";
    for (int i = 0; i < kNumParams; ++i) p.patch[i] = fromNormalised (spec (i), rng.uni());
    p.unknown.emplace_back ("parametro_do_futuro", "0.25");

    std::string error;
    const auto back = readPresets (writePreset (p), error);
    REQUIRE (error.empty());
    REQUIRE (back.size() == 1);
    REQUIRE (back[0].name == p.name);
    REQUIRE (back[0].comment == "linha 1 linha 2");
    REQUIRE (back[0].patch.v == p.patch.v);
    REQUIRE (back[0].unknown == p.unknown);            // dados desconhecidos nao se perdem

    const auto again = readPresets (writePreset (back[0], true) + writePreset (p), error);
    REQUIRE (again.size() == 2);
    REQUIRE (again[0].patch.v == p.patch.v);
}

TEST_CASE ("Preset: arquivos invalidos sao recusados com explicacao", "[presets]")
{
    for (const char* text : { "", "qualquer coisa", "ES3 preset\nosc1_wave = banana\n", "ES3 preset\nlinha sem igual\n" })
    {
        std::string error;
        REQUIRE (readPresets (text, error).empty());
        REQUIRE_FALSE (error.empty());
    }
    std::string error;
    const auto p = readPresets ("\xEF\xBB\xBF" "ES3 preset\r\nname = Windows\r\nvolume = 99\r\nenv3_release = 1.5 s\r\n", error);
    REQUIRE (p.size() == 1);
    REQUIRE (p[0].name == "Windows");
    REQUIRE (p[0].patch[P::Volume] == 6.0f);           // fora da faixa: limitado
    REQUIRE (p[0].patch[P::Env3Rel] == 1500.0f);
}

TEST_CASE ("Leitor .pst: recipiente valido, truncado e estranho", "[presets][pst]")
{
    std::vector<std::uint8_t> f;
    auto put = [&] (std::uint32_t v) { for (int i = 0; i < 4; ++i) f.push_back ((std::uint8_t) (v >> (8 * i))); };
    auto putFloat = [&] (float v) { std::uint32_t b; std::memcpy (&b, &v, 4); put (b); };
    put (0); put (1); put (3);
    for (char c : std::string ("GAMETSPP")) f.push_back ((std::uint8_t) c);
    put (77);
    putFloat (0.5f); putFloat (-2.0f); putFloat (440.0f);
    const size_t mainSize = f.size();
    for (char c : std::string ("ABCD")) f.push_back ((std::uint8_t) c);
    put (2); f.push_back (9); f.push_back (8);
    f[0] = (std::uint8_t) mainSize;

    PstFile p; std::string error;
    REQUIRE (readPst (f.data(), f.size(), p, error));
    REQUIRE (p.pluginId == 77);
    REQUIRE (p.values == std::vector<float> { 0.5f, -2.0f, 440.0f });
    REQUIRE (p.chunks.size() == 1);
    REQUIRE (p.chunks[0].first == "ABCD");
    REQUIRE (describePst (p, "x.pst").find ("440") != std::string::npos);

    REQUIRE_FALSE (readPst (f.data(), 30, p, error));
    REQUIRE_FALSE (error.empty());
    REQUIRE_FALSE (readPst (f.data(), 3, p, error));
    f[12] = 'X';
    REQUIRE_FALSE (readPst (f.data(), f.size(), p, error));

    Random rng (3);                                    // lixo aleatorio nao pode derrubar o leitor
    for (int t = 0; t < 2000; ++t)
    {
        std::vector<std::uint8_t> junk ((size_t) (rng.uni() * 200));
        for (auto& b : junk) b = (std::uint8_t) (rng.uni() * 255);
        if (junk.size() >= 20) std::memcpy (junk.data() + 12, "GAMETSPP", 8);
        readPst (junk.data(), junk.size(), p, error);
    }
}

TEST_CASE ("RND: respeita o grupo, os limites e os parametros protegidos", "[presets][rnd]")
{
    Random rng (11);
    const int groups = (int) randomGroupNames().size();
    for (int g = 0; g < groups; ++g)
    {
        std::set<int> changed;
        for (int t = 0; t < 40; ++t)
        {
            Patch p;
            p[P::VecCount] = 8;
            for (int i = 1; i < 8; ++i) p[P::point (i, P::PtTime)] = 100.0f * (float) i;
            const Patch before = p;
            randomise (p, g, 1.0f, rng);
            for (int i = 0; i < kNumParams; ++i)
            {
                REQUIRE (p[i] == constrain (spec (i), p[i]));
                if (p[i] != before[i]) changed.insert (i);
            }
            REQUIRE (p[P::VecSustain] <= p[P::VecCount]);
            REQUIRE (p[P::VecLoop] <= p[P::VecCount]);
        }
        INFO (randomGroupNames()[(size_t) g]);
        REQUIRE_FALSE (changed.empty());
        for (int i : { (int) P::Volume, (int) P::FltOn, (int) P::Osc1On, (int) P::Osc2On, (int) P::Osc3On, (int) P::Tune, (int) P::Aliasing, (int) P::CtrlA })
            REQUIRE (changed.count (i) == 0);
        if (randomGroupNames()[(size_t) g] == "Filters")
            for (int i : changed) REQUIRE (spec (i).group == Group::Filter);
        if (g == 1) for (int i : changed) REQUIRE (spec (i).group != Group::Router);
    }

    // intensidade minima altera pouco
    Patch a, b;
    randomise (b, 0, 0.0f, rng);
    for (int i = 0; i < kNumParams; ++i)
        if (spec (i).kind == ParamKind::Float)
            REQUIRE (std::fabs (toNormalised (spec (i), a[i]) - toNormalised (spec (i), b[i])) < 0.011f);
}

TEST_CASE ("Sons sorteados em intensidade maxima nunca quebram o audio", "[presets][rnd][estabilidade]")
{
    Random rng (2024);
    for (int t = 0; t < 60; ++t)
    {
        Patch p;
        p[P::VecMode] = (float) (t % 4);
        randomise (p, 0, 1.0f, rng);
        Session s (p);
        for (int n : { 36, 60, 67, 96 }) s.engine.noteOn (n, 0.9f);
        const auto a = s.render (0.4);
        for (int n : { 36, 60, 67, 96 }) s.engine.noteOff (n);
        const auto b = s.render (0.2);
        REQUIRE (allFinite (a.left)); REQUIRE (allFinite (a.right)); REQUIRE (allFinite (b.left));
        INFO ("sorteio " << t << " pico " << peak (a.left));
        REQUIRE (peak (a.left) < 40.0);
    }
}
