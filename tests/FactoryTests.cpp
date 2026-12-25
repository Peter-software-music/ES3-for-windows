// Presets de fabrica: arquivo valido, volume, fim em silencio e uso real do recurso que da nome a cada categoria.
#include <fstream>
#include <map>
#include <set>
#include <sstream>

#include <catch2/catch_test_macros.hpp>

#include "TestTools.h"
#include "presets/Preset.h"

using namespace es3;
using namespace es3::test;

namespace
{
std::vector<Preset> readBank (const char* file)
{
    std::ifstream in (file, std::ios::binary);
    std::stringstream text;
    text << in.rdbuf();
    std::string error;
    auto l = readPresets (text.str(), error);
    INFO (error);
    REQUIRE_FALSE (l.empty());
    for (auto& p : l) p.patch[P::Aliasing] = spec (P::Aliasing).def;        // como no plugin (PresetManager)
    return l;
}
const std::vector<Preset>& bank()   { static const auto list = readBank (ES3_FACTORY_BANK); return list; }
const std::vector<Preset>& second() { static const auto list = readBank (ES3_FACTORY_BANK_2); return list; }
std::vector<Preset> both()          { auto all = bank(); all.insert (all.end(), second().begin(), second().end()); return all; }

// desliga o recurso da categoria; o som tem de mudar
Patch without (const Preset& p)
{
    Patch q = p.patch;
    auto dropRoutes = [&] (auto match)
    {
        for (int r = 0; r < kNumRouters; ++r)
            if (match ((Target) q.i (P::router (r, P::RTarget)), (Source) q.i (P::router (r, P::RSource)))) q[P::router (r, P::RBypass)] = 1;
    };
    if (p.category == "Sync")
        for (int o : { 1, 2 }) { auto& w = q[P::osc (o, P::OWave)]; if (w == 2.0f) w = 5.0f; if (w == 3.0f) w = 6.0f; }
    if (p.category == "Ring") q[P::Osc2Wave] = 5;
    if (p.category == "FM")
    {
        q[P::Osc1Wave] = 5;
        dropRoutes ([] (Target t, Source) { return t == Target::Osc1Wave || t == Target::Osc1WaveB || t == Target::OscWaves; });
    }
    if (p.category == "Filtros") q[P::FltOn] = 0;
    if (p.category == "Envelopes")
        for (int e : { 2, 3 }) { q[P::env23 (e, P::EAtkMin)] = q[P::env23 (e, P::EAtkMax)] = 0; q[P::env23 (e, P::ESus)] = 1; q[P::env23 (e, P::ESusTime)] = 0; }
    if (p.category == "LFOs") dropRoutes ([] (Target, Source s) { return s == Source::Lfo1 || s == Source::Lfo2; });
    if (p.category == "Modula\xC3\xA7\xC3\xA3o") dropRoutes ([] (Target, Source) { return true; });
    if (p.category == "Vector") q[P::VecMode] = 0;
    if (p.category == "Efeitos") q[P::DistAmount] = q[P::ModFxIntensity] = 0;
    return q;
}

bool contains (const std::string& s, const char* w) { return s.find (w) != std::string::npos; }
}

TEST_CASE ("Presets de fabrica: arquivo valido, nomes unicos e todas as categorias", "[presets][fabrica]")
{
    std::set<std::string> names;
    std::map<std::string, int> categories;
    for (const auto& p : bank())
    {
        INFO (p.name);
        CHECK_FALSE (p.name.empty());
        CHECK_FALSE (p.comment.empty());
        CHECK (names.insert (p.name).second);
        CHECK_FALSE (p.englishName.empty());                       // nas duas linguas
        CHECK_FALSE (p.englishComment.empty());
        CHECK (names.insert ("en:" + p.englishName).second);
        CHECK (p.unknown.empty());                                 // nenhum identificador escrito errado
        for (const auto& text : { p.name, p.comment, p.englishName, p.englishComment })             // sons proprios: nada de nomes de terceiros
            for (const char* other : { "Apple", "Logic", "ES2" }) CHECK_FALSE (contains (text, other));
        ++categories[p.category];
    }
    for (const char* c : { "Ondas puras", "Osciladores", "Sync", "Ring", "FM", "Filtros", "Envelopes", "LFOs", "Modula\xC3\xA7\xC3\xA3o", "Vector", "Efeitos" })
    {
        INFO (c);
        CHECK (categories[c] >= 5);
    }
    CHECK (categories.size() == 11);
    CHECK (bank().front().name == "Inicial");
    CHECK (bank().front().patch.v == Patch().v);                   // o primeiro e o som padrao do plugin
}

TEST_CASE ("Presets de fabrica: soam sem estourar e terminam em silencio", "[presets][fabrica]")
{
    for (const auto& p : both())
    {
        INFO (p.name);
        Session s (p.patch, 44100.0);
        s.engine.setTempo (120.0);
        for (int n : { 48, 60, 67 }) s.engine.noteOn (n, 0.85f);
        const auto a = s.render (1.0);
        CHECK (allFinite (a.left));
        CHECK (allFinite (a.right));
        const double top = std::max (peak (a.left), peak (a.right));
        CHECK (top > 0.05);
        CHECK (top < 1.12);                                    // o pulso puro chega a 1,10: com menos aliasing, a borda passa um pouco do degrau
        for (int n : { 48, 60, 67 }) s.engine.noteOff (n);
        double waited = 0;
        while (s.engine.activeVoices() > 0 && waited < 12.0) { s.render (0.25); waited += 0.25; }
        CHECK (s.engine.activeVoices() == 0);
        s.render (0.5);
        CHECK (peak (s.render (0.1).left) < 1.0e-4);
    }
}

TEST_CASE ("Presets de fabrica: controladores no extremo nao geram valores invalidos nem estouros", "[presets][fabrica]")
{
    for (const auto& p : both())
        for (const float bend : { -1.0f, 1.0f })
        {
            INFO (p.name << " bend " << bend);
            Session s (p.patch, 48000.0);
            s.engine.controller (1, 127);
            s.engine.channelPressure (1.0f);
            s.engine.pitchBend (bend);
            for (int n : { 24, 60, 103 }) s.engine.noteOn (n, 1.0f);
            const auto a = s.render (0.5);
            CHECK (allFinite (a.left));
            CHECK (allFinite (a.right));
            CHECK (std::max (peak (a.left), peak (a.right)) < 2.0);
        }
}

TEST_CASE ("Presets de fabrica: cada um usa de verdade o recurso da sua categoria", "[presets][fabrica]")
{
    auto play = [] (const Patch& q)
    {
        Session s (q, 48000.0);
        s.engine.controller (1, 100);
        s.engine.channelPressure (0.8f);
        s.engine.pitchBend (0.6f);
        s.engine.noteOn (43, 0.9f);
        s.engine.noteOn (72, 0.9f);
        return s.render (0.8);
    };
    for (const auto& p : bank())
    {
        if (p.category == "Ondas puras" || p.category == "Osciladores") continue;
        INFO (p.name);
        const auto a = play (p.patch), b = play (without (p));
        double difference = 0, level = 0;
        for (size_t i = 0; i < a.size(); ++i)
        {
            difference += std::pow (a.left[i] - b.left[i], 2.0) + std::pow (a.right[i] - b.right[i], 2.0);
            level += std::pow (a.left[i], 2.0) + std::pow (a.right[i], 2.0);
        }
        CHECK (difference > 0.02 * level);
    }
}

TEST_CASE ("Presets de fabrica 2: nomes proprios, sem repetir os da primeira colecao, e volumes parecidos", "[presets][fabrica]")
{
    std::set<std::string> names;
    for (const auto& p : bank()) { names.insert (p.name); names.insert (p.englishName); }
    std::map<std::string, int> categories;
    std::vector<double> levels;
    for (const auto& p : second())
    {
        INFO (p.name);
        CHECK (names.insert (p.name).second);
        CHECK ((p.englishName == p.name || names.insert (p.englishName).second));
        CHECK_FALSE (p.comment.empty());
        CHECK_FALSE (p.englishComment.empty());
        CHECK (p.unknown.empty());
        CHECK (p.patch.i (P::Character) == (int) SoundCharacter::Classic);
        for (const auto& text : { p.name, p.comment, p.englishName, p.englishComment })
            for (const char* other : { "Apple", "Logic", "ES2", "Virus", "Nord", "Sylenth", "JP-", "Roland", "Gaga", "Guetta", "Akon" }) CHECK_FALSE (contains (text, other));
        ++categories[p.category];
        Session s (p.patch, 44100.0);
        s.engine.setTempo (125.0);
        s.engine.noteOn (p.category == "Baixos" ? 36 : 60, 0.85f);
        const auto a = s.render (p.category == "Pads" || p.category == "Impactos e subidas" ? 6.0 : 2.0);
        double loudest = 0.0;
        for (size_t i = 0; i + 4410 <= a.size(); i += 2205) loudest = std::max (loudest, rms (a.left, i, 4410));
        CHECK (toDb (loudest) > -32.0);
        CHECK (toDb (loudest) < -10.0);
    }
    CHECK (second().size() >= 40);
    CHECK (categories.size() == 7);
}
