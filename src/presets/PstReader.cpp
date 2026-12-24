#include "PstReader.h"

#include "../params/Language.h"
#include "Family.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace es3
{

namespace
{
constexpr size_t kHeaderSize = 24, kPointFloats = 5, kNumPoints = 15;

struct Bytes
{
    const std::uint8_t* d;
    size_t size;
    bool big = false;

    std::uint32_t u32 (size_t at) const
    {
        const auto* p = d + at;
        return big ? (std::uint32_t) p[3] | (std::uint32_t) p[2] << 8 | (std::uint32_t) p[1] << 16 | (std::uint32_t) p[0] << 24
                   : (std::uint32_t) p[0] | (std::uint32_t) p[1] << 8 | (std::uint32_t) p[2] << 16 | (std::uint32_t) p[3] << 24;
    }
    float f32 (size_t at) const { const std::uint32_t bits = u32 (at); float v; std::memcpy (&v, &bits, 4); return v; }
};

// Assinatura no cabecalho que comeca em "at": 1 = numeros "little endian", 2 = "big endian", 0 = nao e um cabecalho.
int signature (const std::uint8_t* d, size_t size, size_t at)
{
    if (at + kHeaderSize > size) return 0;
    auto is = [&] (const char* s) { return std::memcmp (d + at + 12, s, 8) == 0; };
    return is ("GAMETSPP") || is ("GAMEPMAS") ? 1 : (is ("EMAGPPST") || is ("EMAGSAMP") ? 2 : 0);
}
}

bool readPst (const std::uint8_t* d, size_t size, PstFile& out, std::string& error)
{
    out = {};
    int order = signature (d, size, 0);
    if (order == 0)
    {
        error = tr ("O arquivo não tem a assinatura de um preset do Logic (Plug-in Setting).", "The file does not carry the signature of a Logic preset (Plug-in Setting).");
        return false;
    }
    size_t at = 0;
    if (const int inner = signature (d, size, kHeaderSize); inner != 0) { at = kHeaderSize; order = inner; out.oldest = true; }

    const Bytes b { d, size, order == 2 };
    const size_t count = b.u32 (at + 8);
    out.bigEndian = b.big;
    out.version = b.u32 (at + 4);
    out.pluginId = b.u32 (at + 20);
    at += kHeaderSize;
    if (count > 65536 || 4 * count > size - at)
    {
        error = tr ("O arquivo está incompleto: termina antes do fim dos parâmetros anunciados (", "The file is incomplete: it ends before all the announced parameters (") + std::to_string (count) + ").";
        return false;
    }
    out.values.resize (count);
    for (size_t i = 0; i < count; ++i, at += 4) out.values[i] = b.f32 (at);

    // ES2: os pontos do envelope vetorial vem logo depois dos parametros, sem cabecalho proprio
    if (out.pluginId == kEs2PluginId && size - at >= 4 * kPointFloats * kNumPoints)
    {
        out.points.resize (kNumPoints);
        for (auto& p : out.points)
            for (auto& v : p) { v = b.f32 (at); at += 4; }
    }

    // blocos extras: nome de quatro letras e tamanho, que inclui os 8 bytes deste cabecalho
    while (at + 8 <= size)
    {
        std::string tag (reinterpret_cast<const char*> (d + at), 4);
        if (! b.big) std::reverse (tag.begin(), tag.end());
        const size_t length = b.u32 (at + 4);
        if (length < 8 || length > size - at) break;
        out.chunks.emplace_back (std::move (tag), std::vector<std::uint8_t> (d + at + 8, d + at + length));
        at += length;
    }
    if (at < size) out.chunks.emplace_back ("resto", std::vector<std::uint8_t> (d + at, d + size));
    return true;
}

std::string describePst (const PstFile& f, const std::string& fileName)
{
    char b[160];
    const auto synth = synthFromPlugin (f.pluginId);
    const std::string known = synth == Synth::Count ? "" : std::string (" (") + synthInfo (synth).name + ")";
    auto nameOf = [synth] (size_t i)
    {
        if (synth == Synth::Es2) return "  " + es2ParameterName ((int) i - 1);
        for (const auto& c : familyControls (synth == Synth::Count ? Synth::Es3 : synth)) if (c.position == (int) i) return std::string ("  ") + c.name;
        return std::string();
    };
    std::string s = std::string (tr ("Conteúdo do preset .pst, lido pelo ES3\nArquivo: ", "Contents of the .pst preset, as read by ES3\nFile: ")) + fileName + "\n";
    std::snprintf (b, sizeof b, tr ("Identificador do plug-in: %u%s\nVersão do recipiente: %u\nParâmetros: %zu\n\n", "Plug-in identifier: %u%s\nContainer version: %u\nParameters: %zu\n\n"),
                   f.pluginId, known.c_str(), f.version, f.values.size());
    s += b;
    for (size_t i = 0; i < f.values.size(); ++i)
    {
        std::snprintf (b, sizeof b, "%4zu  %-14.9g", i, (double) f.values[i]);
        s += b;
        s += nameOf (i) + "\n";
    }
    if (! f.points.empty()) s += tr ("\nPontos do envelope vetorial (X, Y, Pad X, Pad Y, tempo em ms)\n", "\nVector envelope points (X, Y, Pad X, Pad Y, time in ms)\n");
    for (size_t i = 0; i < f.points.size(); ++i)
    {
        const auto& p = f.points[i];
        std::snprintf (b, sizeof b, "%4zu  %.6g  %.6g  %.6g  %.6g  %.6g\n", i + 1, (double) p[0], (double) p[1], (double) p[2], (double) p[3], (double) p[4]);
        s += b;
    }
    for (const auto& [tag, bytes] : f.chunks)
    {
        std::snprintf (b, sizeof b, tr ("Bloco extra '%s': %zu bytes\n", "Extra block '%s': %zu bytes\n"), tag.c_str(), bytes.size());
        s += b;
    }
    return s;
}

} // namespace es3
