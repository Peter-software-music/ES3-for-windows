#include "Preset.h"

#include <charconv>
#include <cstdio>

namespace es3
{

namespace
{
constexpr const char* kHeader = "ES3 preset";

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

std::string writePreset (const Preset& p, bool onlyChanged)
{
    std::string out = std::string (kHeader) + "\n";
    auto line = [&] (const std::string& key, const std::string& value) { out += key + " = " + singleLine (value) + "\n"; };
    line ("name", p.name);
    line ("category", p.category);
    if (! p.author.empty())  line ("author", p.author);
    if (! p.comment.empty()) line ("comment", p.comment);
    for (int i = 0; i < kNumParams; ++i)
        if (! onlyChanged || p.patch[i] != spec (i).def)
            line (spec (i).id, number (p.patch[i]));
    for (const auto& [key, value] : p.unknown) line (key, value);
    return out;
}

std::vector<Preset> readPresets (const std::string& text, std::string& error)
{
    std::vector<Preset> list;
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
        if (line == kHeader) { list.emplace_back(); continue; }
        if (list.empty())
        {
            error = "Este arquivo nao e um preset do ES3.";
            return {};
        }
        const auto eq = line.find ('=');
        if (eq == std::string::npos)
        {
            error = "Linha " + std::to_string (lineNumber) + " invalida: " + line;
            return {};
        }
        const std::string key = trimmed (line.substr (0, eq)), value = trimmed (line.substr (eq + 1));
        auto& p = list.back();
        if (key == "name") p.name = value;
        else if (key == "category") p.category = value;
        else if (key == "author") p.author = value;
        else if (key == "comment") p.comment = value;
        else if (const int i = findParam (key); i >= 0)
        {
            float v = 0.0f;
            if (parse (value, v) || textToValue (i, value, v)) p.patch[i] = constrain (spec (i), v);
            else
            {
                error = "Valor invalido na linha " + std::to_string (lineNumber) + ": " + line;
                return {};
            }
        }
        else p.unknown.emplace_back (key, value);
    }
    if (list.empty()) error = "O arquivo esta vazio.";
    return list;
}

} // namespace es3
