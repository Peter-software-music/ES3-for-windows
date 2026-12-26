// Presets em texto, leitor .pst e botao RND.
#include <cstring>
#include <set>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "PstBuilder.h"
#include "TestTools.h"
#include "dsp/DigiwaveImport.h"
#include "params/Language.h"
#include "presets/Es2Import.h"
#include "presets/Randomise.h"

using namespace es3;
using namespace es3::test;
using Catch::Approx;

TEST_CASE ("Preset: gravar e ler devolve exatamente os mesmos valores", "[presets]")
{
    Random rng (5);
    Preset p;
    p.name = "Teste \xC3\xA7\xC3\xA3o"; p.category = "Baixos"; p.author = "ES3"; p.comment = "linha 1\nlinha 2";
    for (int i = 0; i < kNumParams; ++i) p.patch[i] = fromNormalised (spec (i), rng.uni());
    p.unknown.emplace_back ("parametro_do_futuro", "0.25");
    p.digiwaves[1] = { kEs2Bank, "glas1" };
    p.digiwaves[2] = { "Minhas ondas/Graves", "onda 12" };

    std::string error;
    const auto back = readPresets (writePreset (p), error);
    REQUIRE (error.empty());
    REQUIRE (back.size() == 1);
    REQUIRE (back[0].name == p.name);
    REQUIRE (back[0].comment == "linha 1 linha 2");
    REQUIRE (back[0].patch.v == p.patch.v);
    REQUIRE (back[0].unknown == p.unknown);            // dados desconhecidos nao se perdem
    REQUIRE (back[0].digiwaves == p.digiwaves);

    const auto again = readPresets (writePreset (back[0], true) + writePreset (p), error);
    REQUIRE (again.size() == 2);
    REQUIRE (again[0].patch.v == p.patch.v);
}

TEST_CASE ("Preset: o Aliasing gravado pela versao 1.0.0 passa para a escala nova", "[presets][versoes]")
{
    std::string error;
    auto read = [&] (const std::string& text) { const auto p = readPresets (text, error); REQUIRE (p.size() == 1); return p[0]; };
    auto old = [&] (const char* value) { return read (std::string ("ES3 preset\nname = Antigo\naliasing = ") + value + "\n").patch[P::Aliasing]; };
    REQUIRE (old ("0.5") == 0.5f);                                 // quem nunca mexeu ficou no padrao da 1.5.0
    REQUIRE (old ("0") == 0.0f);
    REQUIRE (old ("0.8") == Approx (0.5));                         // 80% virou 50%
    REQUIRE (old ("1") == Approx (0.65));                          // o antigo maximo, sem correcao nenhuma
    REQUIRE (old ("0.4") == Approx (0.24));
    REQUIRE (read ("ES3 preset\nformat = 2\naliasing = 0.8\n").patch[P::Aliasing] == 0.8f);        // ja na escala nova
    // sem a linha vale o padrao da epoca do arquivo: 50% ate a 1.5.4 e 40% depois
    for (const char* format : { "", "format = 2\n", "format = 4\n" }) REQUIRE (read (std::string ("ES3 preset\n") + format + "name = Sem a linha\n").patch[P::Aliasing] == 0.5f);
    REQUIRE (spec (P::Aliasing).def == 0.4f);
    REQUIRE (read ("ES3 preset\nformat = 5\nname = Sem a linha\n").patch[P::Aliasing] == 0.4f);
    REQUIRE (read (writePreset ({}, true)).patch.v == Patch().v);
    Preset p;
    p.patch[P::Aliasing] = 0.9f;
    REQUIRE (read (writePreset (p)).patch[P::Aliasing] == 0.9f);

    // em um banco, cada preset tem a propria versao
    const auto list = readPresets ("ES3 preset\nformat = 2\naliasing = 0.8\nES3 preset\naliasing = 0.8\n", error);
    REQUIRE (list.size() == 2);
    REQUIRE (list[0].patch[P::Aliasing] == 0.8f);
    REQUIRE (list[1].patch[P::Aliasing] == Approx (0.5));
}

TEST_CASE ("Preset: conversoes da versao 1.0.0 recuperam a Digiwave original do ES2", "[presets][versoes][digiwaves]")
{
    std::string error;
    auto read = [&] (const char* comment, int digiwave)
    {
        const auto p = readPresets ("ES3 preset\ncomment = " + std::string (comment) + "\nosc1_digiwave = " + std::to_string (digiwave) + "\n", error);
        REQUIRE (p.size() == 1);
        return p[0];
    };
    const char* converted = "Convertido de um preset do ES2 (.pst).";
    float fm2 = 0;
    REQUIRE (textToValue (P::Osc1Digi, "fm2", fm2));
    const auto a = read (converted, (int) fm2);                                 // "fm2" substituia a onda 7 do ES2
    REQUIRE (a.digiwaves[0] == DigiwaveRef { kEs2Bank, es2DigiwaveNames()[7] });
    REQUIRE (a.patch.i (P::Osc1Digi) == nativeForEs2 (7) + 1);
    REQUIRE (read (converted, 1).digiwaves[0] == DigiwaveRef { kEs2Bank, "sine" });
    REQUIRE (read ("Som feito no ES3", (int) fm2).digiwaves[0].bank.empty());         // presets comuns nao mudam
    REQUIRE (read ("Som feito no ES3", (int) fm2).patch[P::Osc1Digi] == fm2);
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

namespace
{
using Format = PstBuilder::Format;

Es2Import convert (const PstBuilder& b, Format format = Format::Little)
{
    const auto bytes = b.build (format);
    PstFile f; std::string error; Es2Import out;
    REQUIRE (readPst (bytes.data(), bytes.size(), f, error));
    REQUIRE (convertEs2 (f, "Teste", out, error));
    return out;
}

bool mentions (const Es2Import& r, const char* text)
{
    for (const auto& n : r.notes) if (n.find (text) != std::string::npos) return true;
    return false;
}
}

TEST_CASE ("Leitor .pst: as tres variantes, arquivo truncado e lixo", "[presets][pst]")
{
    PstBuilder b (154);
    b[0] = 440.0f; b[5] = -2.5f;
    b.points[14][4] = 777;
    for (auto format : { Format::Little, Format::Big, Format::Oldest })
    {
        const auto bytes = b.build (format);
        PstFile p; std::string error;
        REQUIRE (readPst (bytes.data(), bytes.size(), p, error));
        REQUIRE (p.pluginId == kEs2PluginId);
        REQUIRE (p.values == b.values);
        REQUIRE (p.points.size() == 15);
        REQUIRE (p.points[14][4] == 777);
        REQUIRE (p.bigEndian == (format == Format::Big));
        REQUIRE (p.oldest == (format == Format::Oldest));
        REQUIRE (p.chunks.empty());
        const auto text = describePst (p, "x.pst");
        REQUIRE (text.find ("440") != std::string::npos);
        REQUIRE (text.find ("Glide (ms)") != std::string::npos);

        for (size_t size : { (size_t) 0, (size_t) 3, (size_t) 30, (size_t) 200 }) REQUIRE_FALSE (readPst (bytes.data(), size, p, error));
        REQUIRE_FALSE (error.empty());
    }

    b.recentBlock = true;
    for (auto format : { Format::Little, Format::Big })
    {
        const auto bytes = b.build (format);
        PstFile p; std::string error;
        REQUIRE (readPst (bytes.data(), bytes.size(), p, error));
        REQUIRE (p.chunks.size() == 2);
        REQUIRE (p.chunks[0].first == "NPAL");
        REQUIRE (p.chunks[1].first == "VENV");
        REQUIRE (p.chunks[1].second.size() == 324);
    }

    Random rng (3);                                    // lixo aleatorio nao pode derrubar o leitor nem o conversor
    for (int t = 0; t < 3000; ++t)
    {
        std::vector<std::uint8_t> junk = t % 2 == 0 ? std::vector<std::uint8_t> ((size_t) (rng.uni() * 200)) : b.build (t % 3 == 0 ? Format::Big : Format::Little);
        if (t % 2 == 0) for (auto& x : junk) x = (std::uint8_t) (rng.uni() * 255);
        else for (int k = 0; k < 40; ++k) junk[24 + (size_t) (rng.uni() * (float) (junk.size() - 25))] = (std::uint8_t) (rng.uni() * 255);
        if (junk.size() >= 24) std::memcpy (junk.data() + 12, t % 3 == 0 ? "EMAGPPST" : "GAMETSPP", 8);
        PstFile p; std::string error; Es2Import out;
        if (readPst (junk.data(), junk.size(), p, error) && convertEs2 (p, "lixo", out, error))
            for (int i = 0; i < kNumParams; ++i) REQUIRE (out.preset.patch[i] == constrain (spec (i), out.preset.patch[i]));
    }
}

TEST_CASE ("Conversor do ES2: o resultado nao depende da variante do arquivo", "[presets][pst]")
{
    PstBuilder b (154);
    b[0] = 45; b[1] = 0.25f; b[3] = 2; b[30] = 2; b[33] = 0.4f;
    b.router (0, 1, 1, 3, 0, 0.2f);
    b.points[1][0] = 0.25f;
    const auto little = convert (b), big = convert (b, Format::Big);
    REQUIRE (little.preset.patch.v == big.preset.patch.v);
    // na variante mais antiga, 1 = envelope vetorial ligado (mistura e pad)
    b[140] = 1;
    REQUIRE (convert (b, Format::Oldest).preset.patch.v == little.preset.patch.v);
    REQUIRE (convert (b).preset.patch.i (P::VecMode) == 1);
}

TEST_CASE ("Conversor do ES2: valores e unidades", "[presets][pst]")
{
    PstBuilder b;
    b[0] = 120; b[1] = 0.09f; b[2] = 4; b[3] = 1; b[4] = 12; b[5] = -7; b[6] = 3; b[119] = 1; b[152] = 1; b[153] = 2; b[174] = 5;
    b[7] = -12; b[8] = 3; b[10] = 104; b[15] = 1; b[20] = 55;
    b[24] = 1; b[25] = 0.3f; b[26] = 4; b[30] = 1; b[31] = 1; b[36] = -7.5f; b[145] = 1;
    b[87] = -250; b[89] = 5; b[90] = 5; b[91] = -17; b[92] = 2;
    b[11] = 0; b[16] = 44; b[21] = 250;
    b[93] = 40; b[97] = 4; b[94] = 170; b[95] = 1; b[96] = 2;
    b[98] = 90; b[103] = 9; b[99] = 330; b[100] = 625; b[101] = 0.25f; b[102] = 110; b[104] = 0.5f;
    b[107] = -625;
    b[112] = 10; b[113] = 2000; b[114] = 2; b[115] = 10; b[116] = 40; b[127] = 1;
    b[129] = 3; b[130] = 0; b[131] = 1; b[133] = -23; b[134] = 1; b[138] = 1000; b[175] = -0.3f;
    b[176] = 71;
    const auto r = convert (b);
    const auto& p = r.preset.patch;
    CHECK (p[P::Glide] == 120); CHECK (p[P::Analog] == 0.09f); CHECK (p.i (P::Voices) == 4); CHECK (p.i (P::KeyMode) == 1);
    CHECK (p[P::BendUp] == 12); CHECK (p.on (P::Unison)); CHECK (p.on (P::FltReset)); CHECK (p.i (P::OscStart) == 2); CHECK (p[P::Tune] == -7); CHECK (p.i (P::Cbd) == 3);
    CHECK (p[P::Osc1Coarse] == -12); CHECK (p[P::Osc1Fine] == 3);
    CHECK (p[P::Osc1Wave] == kWaveMax);                                     // senoide com FM maxima
    CHECK (p[P::Osc2Wave] == 1);                                            // ring
    CHECK (p[P::Osc3Wave] == Approx (8.5));                                 // metade do caminho entre quadrada e pulso fino
    CHECK_FALSE (p.on (P::FltOn)); CHECK_FALSE (p.on (P::FltSeries)); CHECK (p.i (P::Flt1Mode) == 4); CHECK (p.i (P::Flt2Slope) == 1); CHECK (p[P::Volume] == -7.5f);
    CHECK (timeFromPosition (-p[P::Lfo1Eg]) == Approx (250)); CHECK (p[P::Lfo1Eg] < 0);
    CHECK (lfoRateHz (p[P::Lfo1Rate]) == Approx (5).epsilon (0.001)); CHECK (p.i (P::Lfo1Wave) == 5);
    CHECK (valueToText (P::Lfo2Rate, p[P::Lfo2Rate]) == "1/2"); CHECK (p.i (P::Lfo2Wave) == 2);
    CHECK (p[P::Env1AtkMin] == 4); CHECK (p[P::Env1AtkMax] == 40); CHECK (p[P::Env1Dec] == 170); CHECK (p.on (P::Env1Release)); CHECK (p.i (P::Env1Mode) == 2);
    CHECK (p[P::Env2AtkMin] == 9); CHECK (p[P::Env2AtkMax] == 90); CHECK (p[P::Env2Sus] == 0.25f); CHECK (p[P::Env2Vel] == 0.5f);
    CHECK (p[P::env23 (2, P::ESusTime)] == Approx (0.5)); CHECK (p[P::env23 (3, P::ESusTime)] == Approx (-0.5));
    CHECK (valueToText (P::DistAmount, p[P::DistAmount]) == "10.0 dB"); CHECK (p.on (P::DistHard)); CHECK (p[P::DistTone] == 0);
    CHECK (p.i (P::ModFxType) == 2); CHECK (p[P::ModFxSpeed] == 1); CHECK (p[P::ModFxIntensity] == Approx (0.4));
    CHECK (valueToText (P::VecLoopRate, p[P::VecLoopRate]) == "2 bars"); CHECK (p.i (P::VecLoopCount) == 11); CHECK (p.i (P::VecLoop) == 2);
    CHECK (r.preset.digiwaves[0] == DigiwaveRef { kEs2Bank, "sine" }); CHECK (r.preset.digiwaves[1] == DigiwaveRef { kEs2Bank, "orgn3" });
    CHECK (r.preset.digiwaves[2] == DigiwaveRef { kEs2Bank, "iron2" }); CHECK (p.i (P::Osc2Digi) == nativeForEs2 (44) + 1);
    CHECK (p[P::VecTimeScale] == 1); CHECK (p.i (P::VecCurve) == 7); CHECK (p.i (P::CtrlA) == 71); CHECK (p.i (P::CtrlB) == 21);
}

TEST_CASE ("Conversor do ES2: Router, avisos e itens sem equivalente", "[presets][pst]")
{
    PstBuilder b;
    b.router (0, 1, 1, 3, 0, 0.2f);                 // LFO2 -> Pitch123 via ModWhl
    b.router (1, 13, 16, 0, 0.5f);                  // Pad-X -> Cutoff 2
    b.router (2, 20, 40, 0, -0.3f);                 // RndN01 -> Lfo1Curve
    b.router (3, 7, 41, 0, 1);                      // Velo -> Diversity (surround)
    b.router (4, 5, 14, 9, 0.1f, 0.4f);             // Max -> Cutoff 1 via ENV1 (numero deduzido)
    b.router (5, 5, 0, 0, 1);                       // sem destino: nao tem efeito
    b[154 + 2 * 1] = 1; b[155 + 2 * 0] = 1;
    b[10] = 0; b[11] = 41;
    const auto r = convert (b);
    const auto& p = r.preset.patch;
    auto slot = [&] (int s, int field) { return p[P::router (s, field)]; };
    CHECK (slot (0, P::RTarget) == (float) (int) Target::Pitch123); CHECK (slot (0, P::RSource) == (float) (int) Source::Lfo2);
    CHECK (slot (0, P::RVia) == (float) (int) Source::ModWhl); CHECK (slot (0, P::RInt) == 0); CHECK (slot (0, P::RViaInt) == 0.2f); CHECK (slot (0, P::RInv) == 1);
    CHECK (slot (1, P::RTarget) == (float) (int) Target::Cutoff2); CHECK (slot (1, P::RSource) == (float) (int) Source::PadX); CHECK (slot (1, P::RBypass) == 1);
    CHECK (slot (2, P::RTarget) == (float) (int) Target::Lfo1Curve); CHECK (slot (2, P::RSource) == (float) (int) Source::RndN01); CHECK (slot (2, P::RInt) == -0.3f);
    CHECK (slot (3, P::RTarget) == 0);
    CHECK (slot (4, P::RVia) == (float) (int) Source::Env1);
    CHECK (slot (5, P::RTarget) == 0);
    CHECK (mentions (r, "Diversity")); CHECK (mentions (r, "Router 3")); CHECK (mentions (r, "Router 5")); CHECK (mentions (r, es2DigiwaveNames()[41]));
    CHECK_FALSE (mentions (r, "Router 1:")); CHECK_FALSE (mentions (r, "Router 6"));
    CHECK (convert (PstBuilder()).notes.empty());                          // um preset simples converte sem ressalvas

    // todos os numeros tem um lugar proprio
    std::set<float> sources, targets, vias;
    for (int n = 0; n <= 40; ++n)
    {
        PstBuilder c;
        c.router (0, std::min (n, 22), n, std::min (n, 22), 0.5f, 0.5f);
        const auto q = convert (c).preset.patch;
        targets.insert (q[P::router (0, P::RTarget)]); sources.insert (q[P::router (0, P::RSource)]); vias.insert (q[P::router (0, P::RVia)]);
    }
    CHECK (targets.size() == 41); CHECK ((int) targets.size() == kNumTargets);
    CHECK (sources.size() == 23); CHECK (vias.size() == 23);

    PstFile other; std::string error; Es2Import out;
    b.pluginId = 188;
    const auto bytes = b.build (Format::Little);
    REQUIRE (readPst (bytes.data(), bytes.size(), other, error));
    CHECK_FALSE (convertEs2 (other, "x", out, error));
    CHECK (error.find ("188") != std::string::npos);
}

TEST_CASE ("Conversor do ES2: pontos do vetor e posicoes paradas", "[presets][pst]")
{
    PstBuilder b;
    b.recentBlock = true;
    b[151] = 15; b[128] = 15; b[136] = 3;
    for (int i = 0; i < 16; ++i)
    {
        b.points[i][0] = (float) i / 15; b.points[i][1] = 1.1547005f * (float) i / 15;
        b.points[i][2] = -1 + (float) i / 8; b.points[i][3] = 0.5f; b.points[i][4] = 10.0f * (float) i;
    }
    b[22] = 0.9f; b[23] = 1.0f; b[117] = 0.7f; b[118] = -0.7f;
    auto p = convert (b).preset.patch;
    CHECK (p.i (P::VecCount) == 16); CHECK (p.i (P::VecSustain) == 16);
    CHECK (p[P::point (15, P::PtMixX)] == 1); CHECK (p[P::point (15, P::PtMixY)] == Approx (1)); CHECK (p[P::point (15, P::PtTime)] == 150);
    CHECK (p[P::point (4, P::PtPadX)] == -0.5f);

    b[140] = 2;                                     // so o pad se move: a mistura fica onde estava, no ponto 1 do ES3
    p = convert (b).preset.patch;
    CHECK (p[P::point (0, P::PtMixX)] == 0.9f); CHECK (p[P::point (0, P::PtMixY)] == Approx (1.0 / 1.1547005)); CHECK (p[P::point (0, P::PtPadX)] == -1);
    b[140] = 3; b[135] = 1;                         // Solo Point: vale a posicao do ponto selecionado
    p = convert (b).preset.patch;
    CHECK (p[P::point (3, P::PtMixX)] == 0.9f); CHECK (p[P::point (3, P::PtPadX)] == 0.7f); CHECK (p[P::point (0, P::PtMixX)] == 0);
}

TEST_CASE ("Gravacao em .pst: o arquivo gerado e lido de volta com os mesmos valores", "[presets][pst]")
{
    Random rng (11);
    for (int t = 0; t < 60; ++t)
    {
        Preset a;
        a.name = "Ida e volta";
        if (t > 0) for (int i = 0; i < kNumParams; ++i) a.patch[i] = fromNormalised (spec (i), rng.uni());
        for (int o = 0; o < kNumOscs; ++o)
        {
            const int number = (int) (rng.next() % 100);
            a.digiwaves[(size_t) o] = { kEs2Bank, es2DigiwaveNames()[(size_t) number] };
            a.patch[P::osc (o, P::ODigi)] = (float) (nativeForEs2 (number) + 1);
            auto& wave = a.patch[P::osc (o, P::OWave)];
            if (wave < (o == 0 ? kOsc1ContinuousStart : kOsc23ContinuousStart)) wave = std::round (wave);      // posicoes fixas do botao
        }
        // o que o ES2 nao guarda: valores proprios do ES3 ou sem efeito
        auto& p = a.patch;
        p[P::Aliasing] = spec (P::Aliasing).def; p[P::VecLoopSmooth] = spec (P::VecLoopSmooth).def;
        p[P::Transpose] = 0;
        for (int m = P::RetiredCharacter; m < kNumParams; ++m) p[m] = 0;
        for (int m = P::MacroDetune; m <= P::MacroRelease; ++m) p[m] = 0;                        // conferidos em MacroTests.cpp
        p[P::point (0, P::PtTime)] = 0;
        for (int i : { (int) P::VecSelected, (int) P::VecSustain, (int) P::VecLoop }) p[i] = std::min (p[i], p[P::VecCount]);
        for (int r = 0; r < kNumRouters; ++r)
        {
            if (p.i (P::router (r, P::RSource)) == 0) p[P::router (r, P::RSource)] = 1;
            if (p.i (P::router (r, P::RVia)) == (int) Source::Max) p[P::router (r, P::RVia)] = 0;      // conferido a parte, abaixo
        }
        for (int i : { (int) P::Lfo2Rate, (int) P::VecLoopRate }) if (p[i] < 0) p[i] = -positionFromSyncIndex (syncIndexFromPosition (-p[i]));      // valores de compasso
        for (int e : { 2, 3 }) if (auto& hold = p[P::env23 (e, P::ESusTime)]; std::fabs (hold) < 0.012f) hold = 0;      // sustentacao infinita
        const int mode = p.i (P::VecMode);
        if (p.on (P::VecSolo)) for (int f = P::PtMixX; f <= P::PtPadY; ++f)       // com Solo Point, a posicao parada e a do ponto escolhido
            if (! (f <= P::PtMixY ? mode == 1 || mode == 3 : mode >= 2)) p[P::point (0, f)] = p[P::point (p.i (P::VecSelected) - 1, f)];

        std::vector<std::string> notes;
        std::string error;
        const auto bytes = exportEs2 (a, notes);
        PstFile file;
        Es2Import back;
        REQUIRE (readPst (bytes.data(), bytes.size(), file, error));
        REQUIRE (file.values.size() == 189);
        REQUIRE (file.points.size() == 15);
        REQUIRE (file.chunks.size() == 2);
        REQUIRE (convertEs2 (file, "Ida e volta", back, error));
        REQUIRE (notes.empty());
        REQUIRE (back.preset.digiwaves == a.digiwaves);
        for (int i = 0; i < kNumParams; ++i)
        {
            INFO ("sorteio " << t << ", " << spec (i).id << ": " << p[i] << " -> " << back.preset.patch[i]);
            REQUIRE (toNormalised (spec (i), back.preset.patch[i]) == Approx (toNormalised (spec (i), p[i])).margin (0.002));
        }
    }

    // "via Max" nao existe no ES2: a linha recebe a intensidade fixa equivalente
    for (bool inverted : { false, true })
    {
        Preset a;
        auto& q = a.patch;
        q[P::router (4, P::RSource)] = (float) (int) Source::Lfo1; q[P::router (4, P::RTarget)] = (float) (int) Target::Pan;
        q[P::router (4, P::RVia)] = (float) (int) Source::Max;     q[P::router (4, P::RInv)] = inverted ? 1.0f : 0.0f;
        q[P::router (4, P::RInt)] = 0.2f;                          q[P::router (4, P::RViaInt)] = 0.7f;
        std::vector<std::string> none;
        std::string error;
        const auto bytes = exportEs2 (a, none);
        PstFile file;
        Es2Import back;
        REQUIRE (readPst (bytes.data(), bytes.size(), file, error));
        REQUIRE (convertEs2 (file, "Max", back, error));
        CHECK (back.preset.patch.i (P::router (4, P::RVia)) == 0);
        CHECK (back.preset.patch[P::router (4, P::RInt)] == Approx (inverted ? 0.2f : 0.7f));
    }

    // o que so o ES3 tem e aproximado, com aviso
    Preset p;
    p.patch[P::Osc1Wave] = 0;
    p.patch[P::Osc1Digi] = 5;
    p.patch[P::Transpose] = spec (P::Transpose).max;
    p.patch[P::Osc2Coarse] = 36;
    std::vector<std::string> notes;
    exportEs2 (p, notes);
    REQUIRE (notes.size() == 2);
}

TEST_CASE ("Mensagens nos dois idiomas", "[presets][idioma]")
{
    std::string pt, en;
    readPresets ("", pt);
    languageSetting() = Language::English;
    readPresets ("", en);
    languageSetting() = Language::Portuguese;
    REQUIRE (pt != en);
    REQUIRE (en == "The file is empty.");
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
