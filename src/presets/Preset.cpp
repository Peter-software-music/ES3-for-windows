#include "Preset.h"

#include <charconv>
#include <cstdio>

#include "../params/Language.h"
#include "Es2Import.h"

namespace es3
{

namespace
{
constexpr const char* kHeader = "ES3 preset";
constexpr int kFormat = 5;

std::string trimmed (const std::string& s)
{
    const auto a = s.find_first_not_of (" \t\r"), b = s.find_last_not_of (" \t\r");
    return a == std::string::npos ? std::string() : s.substr (a, b - a + 1);
}

std::string singleLine (std::string s)
{
    for (auto& c : s) if (c == '\n' || c == '\r') c = ' ';
    return s;
}

// Sem depender do "locale" do Windows, que em portugues usa virgula decimal.
std::string number (float v)
{
    char b[32];
    const auto r = std::to_chars (b, b + sizeof b, v);
    return { b, r.ptr };
}

bool parse (const std::string& s, float& v)
{
    const auto r = std::from_chars (s.data(), s.data() + s.size(), v);
    return r.ec == std::errc() && r.ptr == s.data() + s.size();
}
}

float aliasingFromVersion1 (float v)
{
    if (v == 0.5f) return 0.5f;
    if (v < 0.5f) return 0.6f * v;
    return v < 0.8f ? 0.3f + (v - 0.5f) * (2.0f / 3.0f) : std::min (1.0f, 0.5f + (v - 0.8f) * 0.75f);
}

std::string writePreset (const Preset& p, bool onlyChanged)
{
    std::string out = std::string (kHeader) + "\n";
    auto line = [&] (const std::string& key, const std::string& value) { out += key + " = " + singleLine (value) + "\n"; };
    line ("format", std::to_string (kFormat));
    line ("name", p.name);
    if (! p.englishName.empty()) line ("name_en", p.englishName);
    line ("category", p.category);
    if (! p.origin.empty())  line ("origin", p.origin);
    if (! p.ui.empty())      line ("ui", p.ui);
    if (! p.author.empty())  line ("author", p.author);
    if (! p.comment.empty()) line ("comment", p.comment);
    if (! p.englishComment.empty()) line ("comment_en", p.englishComment);
    for (int i = 0; i < kNumParams; ++i)
        if (! onlyChanged || p.patch[i] != spec (i).def)
            line (spec (i).id, number (p.patch[i]));
    for (int o = 0; o < kNumOscs; ++o)
        if (const auto& d = p.digiwaves[(size_t) o]; ! d.bank.empty())
        {
            line ("osc" + std::to_string (o + 1) + "_digiwave_bank", d.bank);
            line ("osc" + std::to_string (o + 1) + "_digiwave_name", d.wave);
        }
    for (const auto& [key, value] : p.unknown) line (key, value);
    return out;
}

std::vector<Preset> readPresets (const std::string& text, std::string& error)
{
    std::vector<Preset> list;
    int format = 1;
    bool hasAliasing = false, oldCut = false;           // oldCut: os botoes Cut estao na escala da 1.5.3
    bool inHertz[2] {};                                 // "800 Hz" vale em qualquer escala
    auto finish = [&]                       // chamado ao fim de cada preset
    {
        if (list.empty()) return;
        auto& p = list.back();
        if (oldCut) p.patch.convertOldCut (! inHertz[0], ! inHertz[1]);
        if (format >= 2) return;
        if (hasAliasing) p.patch[P::Aliasing] = aliasingFromVersion1 (p.patch[P::Aliasing]);
        recoverEs2Digiwaves (p);
    };
    size_t start = 0;
    if (text.rfind ("\xEF\xBB\xBF", 0) == 0) start = 3;            // marca UTF-8 do Bloco de Notas
    int lineNumber = 0;
    while (start < text.size())
    {
        const size_t end = std::min (text.find ('\n', start), text.size());
        const std::string line = trimmed (text.substr (start, end - start));
        start = end + 1;
        ++lineNumber;
        if (line.empty() || line[0] == '#') continue;
        if (line == kHeader)
        {
            finish();
            list.emplace_back();
            list.back().patch.useOldMix();
            list.back().patch.useOldVolume();
            list.back().patch.useOldAliasing();
            format = 1;
            hasAliasing = inHertz[0] = inHertz[1] = false;
            oldCut = true;
            continue;
        }
        if (list.empty())
        {
            error = tr ("Este arquivo não é um preset do ES3.", "This file is not an ES3 preset.");
            return {};
        }
        const auto eq = line.find ('=');
        if (eq == std::string::npos)
        {
            error = tr ("Linha inválida (", "Invalid line (") + std::to_string (lineNumber) + "): " + line;
            return {};
        }
        const std::string key = trimmed (line.substr (0, eq)), value = trimmed (line.substr (eq + 1));
        auto& p = list.back();
        if (key == "name") p.name = value;
        else if (key == "format")                  // vem antes dos parametros
        {
            float v = 1.0f;
            parse (value, v);
            format = (int) v;
            if (format >= 5) p.patch[P::Aliasing] = spec (P::Aliasing).def;
            if (format >= 4) p.patch[P::Volume] = spec (P::Volume).def;
            oldCut = format < 4;
            if (format >= 3)
                for (int i = 0; i < kMaxVectorPoints; ++i)
                    for (int f : { P::point (i, P::PtMixX), P::point (i, P::PtMixY) }) p.patch[f] = spec (f).def;
        }
        else if (key == "name_en") p.englishName = value;
        else if (key == "category") p.category = value;
        else if (key == "origin") p.origin = value;
        else if (key == "ui") p.ui = value;
        else if (key == "author") p.author = value;
        else if (key == "comment") p.comment = value;
        else if (key == "comment_en") p.englishComment = value;
        else if (key.size() == 18 && key.rfind ("osc", 0) == 0 && key[3] >= '1' && key[3] < '1' + kNumOscs && key.compare (4, 10, "_digiwave_") == 0)
        {
            auto& d = p.digiwaves[(size_t) (key[3] - '1')];
            if (key.compare (14, 4, "bank") == 0) d.bank = value;
            else if (key.compare (14, 4, "name") == 0) d.wave = value;
        }
        else if (key == spec (P::RetiredCharacter).id) oldCut = value != "0" && value != spec (P::RetiredCharacter).choices[0];      // da 1.5.4 a 1.5.6
        else if (const int i = findParam (key); i >= 0)
        {
            hasAliasing |= i == P::Aliasing;
            float v = 0.0f;
            const bool plain = parse (value, v);
            if (plain || textToValue (i, value, v))
            {
                if (spec (i).unit == Unit::CutNorm) inHertz[i == P::Flt1Cut ? 0 : 1] = ! plain;
                p.patch[i] = constrain (spec (i), v);
            }
            else
            {
                error = tr ("Valor inválido na linha ", "Invalid value in line ") + std::to_string (lineNumber) + ": " + line;
                return {};
            }
        }
        else p.unknown.emplace_back (key, value);
    }
    finish();
    if (list.empty()) error = tr ("O arquivo está vazio.", "The file is empty.");
    return list;
}

} // namespace es3
