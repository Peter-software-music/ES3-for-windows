#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <fstream>
#include <set>
#include <sstream>

#include "params/Parameters.h"

using namespace es3;
using Catch::Approx;

TEST_CASE ("A tabela de parametros e consistente", "[parametros]")
{
    std::set<std::string> ids;
    for (int i = 0; i < kNumParams; ++i)
    {
        const auto& s = spec (i);
        INFO ("indice " << i << " id " << s.id);
        REQUIRE_FALSE (s.id.empty());
        REQUIRE_FALSE (s.name.empty());
        REQUIRE (ids.insert (s.id).second);
        REQUIRE (s.max > s.min);
        REQUIRE (s.def >= s.min);
        REQUIRE (s.def <= s.max);
        REQUIRE (findParam (s.id) == i);
        if (s.kind == ParamKind::Choice) REQUIRE ((int) s.choices.size() == (int) s.max + 1);
    }
    REQUIRE (findParam ("nao_existe") == -1);
    REQUIRE ((int) targetNames().size() == kNumTargets);
    REQUIRE ((int) sourceNames().size() == kNumSources);
}

// Projetos salvos dependem dos IDs e das faixas. Este teste compara a tabela com a lista publicada.
// Parametros novos podem ser acrescentados (atualizando o arquivo), mas os existentes nao podem mudar.
TEST_CASE ("IDs e faixas publicados nao mudaram", "[parametros][regressao]")
{
    std::ifstream file (std::string (ES3_TEST_DATA_DIR) + "/parameter_ids.txt");
    REQUIRE (file.good());
    std::string line;
    int count = 0;
    while (std::getline (file, line))
    {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream in (line);
        std::string id; float mn = 0, mx = 0;
        in >> id >> mn >> mx;
        INFO ("parametro publicado: " << id);
        const int i = findParam (id);
        REQUIRE (i >= 0);
        REQUIRE (spec (i).min == Approx (mn));
        REQUIRE (spec (i).max == Approx (mx));
        ++count;
    }
    REQUIRE (count == kNumParams);
}

TEST_CASE ("Valor normalizado vai e volta sem perda", "[parametros]")
{
    for (int i = 0; i < kNumParams; ++i)
    {
        const auto& s = spec (i);
        if (s.retired) { REQUIRE (fromNormalised (s, 1.0f) == s.def); continue; }              // preso no padrao
        INFO (s.id);
        for (float n = 0.0f; n <= 1.0f; n += 0.05f)
        {
            const float v = fromNormalised (s, n);
            REQUIRE (v >= s.min);
            REQUIRE (v <= s.max);
            const float back = fromNormalised (s, toNormalised (s, v));
            REQUIRE (back == Approx (v).margin ((s.max - s.min) * 2e-5).epsilon (1e-3));
        }
        REQUIRE (constrain (s, std::nanf ("")) == s.def);
        REQUIRE (constrain (s, s.max + 1000.0f) == s.max);
    }
}

TEST_CASE ("Texto exibido pode ser digitado de volta", "[parametros]")
{
    for (int i = 0; i < kNumParams; ++i)
    {
        const auto& s = spec (i);
        for (float n = 0.0f; n <= 1.0f; n += 0.1f)
        {
            const float v = fromNormalised (s, n);
            const auto text = valueToText (i, v);
            INFO (s.id << " valor " << v << " texto '" << text << "'");
            REQUIRE_FALSE (text.empty());
            float parsed = 0.0f;
            REQUIRE (textToValue (i, text, parsed));
            // o texto e arredondado; basta que o valor digitado de novo produza o mesmo texto
            REQUIRE (valueToText (i, parsed) == text);
        }
    }
    float v = 0.0f;
    REQUIRE (textToValue (P::Env3Dec, "1,5 s", v));
    REQUIRE (v == Approx (1500.0f));
    REQUIRE (textToValue (P::Lfo2Rate, "1/4", v));
    REQUIRE (v < 0.0f);
    REQUIRE (valueToText (P::Lfo2Rate, v) == "1/4");
    REQUIRE_FALSE (textToValue (P::Tune, "abc", v));
}

TEST_CASE ("Tabelas documentadas no manual do ES2", "[parametros][manual]")
{
    // intensidade de pitch do router
    REQUIRE (pitchModCents (0.08f) == Approx (10.0f).margin (0.01));
    REQUIRE (pitchModCents (0.20f) == Approx (50.0f).margin (0.01));
    REQUIRE (pitchModCents (0.28f) == Approx (100.0f).margin (0.01));
    REQUIRE (pitchModCents (0.36f) == Approx (200.0f).margin (0.01));
    REQUIRE (pitchModCents (0.76f) == Approx (1200.0f).margin (0.05));
    REQUIRE (pitchModCents (1.00f) == Approx (3600.0f));
    REQUIRE (pitchModCents (-1.00f) == Approx (-3600.0f));

    // alvos escalados
    REQUIRE (scaledTargetFactor (0.0f) == Approx (1.0f));
    REQUIRE (scaledTargetFactor (1.0f) == Approx (10.0f));
    REQUIRE (scaledTargetFactor (-1.0f) == Approx (0.04f));

    // valores visiveis no painel de referencia
    REQUIRE (valueToText (P::CtrlA, spec (P::CtrlA).def) == "4 Foot");
    REQUIRE (valueToText (P::CtrlC, spec (P::CtrlC).def) == "16 GP1");
}

// Os valores que o ES2 grava em presets reais caem nestas grades (docs/PRESETS.md).
TEST_CASE ("Curvas dos botoes iguais as do ES2", "[parametros][es2]")
{
    auto at = [] (int i, float position) { return fromNormalised (spec (i), position); };
    REQUIRE (at (P::Analog, 0.5f) == Approx (0.25)); REQUIRE (at (P::SineLevel, 0.5f) == Approx (0.25));
    REQUIRE (at (P::Env2Sus, 0.5f) == Approx (0.25)); REQUIRE (at (P::Env3Sus, 0.5f) == Approx (0.25));
    REQUIRE (at (P::Glide, 0.5f) == Approx (625));
    REQUIRE (at (P::Env3Dec, 0.5f) == Approx (625)); REQUIRE (timeFromPosition (0.5f) == Approx (625));
    REQUIRE (lfoRateHz (0.5f) == Approx (1));
    REQUIRE (toneHz (0) == Approx (2000)); REQUIRE (toneHz (1) == Approx (20000)); REQUIRE (tonePosition (toneHz (0.3f)) == Approx (0.3));
    REQUIRE (fxSpeedHz (0.5f) == Approx (1)); REQUIRE (fxSpeedPosition (fxSpeedHz (0.7f)) == Approx (0.7));

    float v = 0;
    REQUIRE (valueToText (P::DistAmount, 0.5f) == "10.0 dB"); REQUIRE (textToValue (P::DistAmount, "5 dB", v)); REQUIRE (v == Approx (0.25));
    REQUIRE (textToValue (P::DistTone, "6.3 kHz", v)); REQUIRE (toneHz (v) == Approx (6300).epsilon (0.001));
    REQUIRE (textToValue (P::ModFxSpeed, "2.5 Hz", v)); REQUIRE (fxSpeedHz (v) == Approx (2.5).epsilon (0.001));
}

TEST_CASE ("Compassos: 35 valores em ordem, com o centro no mais rapido", "[parametros][es2]")
{
    for (int i = 0; i < kNumSyncValues; ++i)
    {
        REQUIRE (syncIndexFromPosition (positionFromSyncIndex (i)) == i);
        if (i >= 3 && i < 23) REQUIRE (syncValue (i).quarters == Approx (2 * syncValue (i - 3).quarters));     // tercina, normal e pontuada
        if (i >= 23) REQUIRE (syncValue (i).quarters > syncValue (i - 1).quarters);
        float v = 0;
        REQUIRE (textToValue (P::Lfo2Rate, syncValue (i).name, v));
        REQUIRE (v == Approx (-positionFromSyncIndex (i)));
        REQUIRE (valueToText (P::Lfo2Rate, v) == syncValue (i).name);
    }
    REQUIRE (positionFromSyncIndex (kNumSyncValues - 1) == 1);
    REQUIRE (std::string (syncValue (16).name) == "1/2");           // posicoes conferidas na imagem de referencia
    REQUIRE (std::string (syncValue (27).name) == "8 bars");
    REQUIRE (std::string (syncValue (22).name) == "2 bars");        // e em um preset de tutorial documentado
}
