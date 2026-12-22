#include "PstReader.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace es3
{

namespace
{
std::uint32_t u32 (const std::uint8_t* p) { return (std::uint32_t) p[0] | (std::uint32_t) p[1] << 8 | (std::uint32_t) p[2] << 16 | (std::uint32_t) p[3] << 24; }
constexpr size_t kHeaderSize = 24;
}

bool readPst (const std::uint8_t* d, size_t size, PstFile& out, std::string& error)
{
    out = {};
    if (size < kHeaderSize || std::memcmp (d + 12, "GAMETSPP", 8) != 0)
    {
        error = "O arquivo nao tem a assinatura de um Plug-in Setting do Logic.";
        return false;
    }
    const size_t declared = u32 (d), count = u32 (d + 8);
    out.version = u32 (d + 4);
    out.pluginId = u32 (d + 20);
    if (count > 65536 || kHeaderSize + 4 * count > size)
    {
        error = "O arquivo esta incompleto: anuncia " + std::to_string (count) + " parametros, mas termina antes.";
        return false;
    }
    if (declared > size)
    {
        error = "O arquivo esta incompleto: anuncia " + std::to_string (declared) + " bytes e tem " + std::to_string (size) + ".";
        return false;
    }
    out.values.resize (count);
    for (size_t i = 0; i < count; ++i)
    {
        const std::uint32_t bits = u32 (d + kHeaderSize + 4 * i);
        std::memcpy (&out.values[i], &bits, 4);
    }

    size_t at = kHeaderSize + 4 * count;
    while (at + 8 <= size)
    {
        const std::string tag (reinterpret_cast<const char*> (d + at), 4);
        const size_t length = u32 (d + at + 4);
        if (length > size - at - 8) break;
        out.chunks.emplace_back (tag, std::vector<std::uint8_t> (d + at + 8, d + at + 8 + length));
        at += 8 + length;
    }
    if (at < size) out.chunks.emplace_back ("resto", std::vector<std::uint8_t> (d + at, d + size));
    return true;
}

std::string describePst (const PstFile& f, const std::string& fileName)
{
    char b[96];
    std::string s = "Relatorio de Plug-in Setting (.pst) gerado pelo ES3\nArquivo: " + fileName + "\n";
    std::snprintf (b, sizeof b, "Identificador do plug-in: %u\nVersao do recipiente: %u\nParametros: %zu\n\n", f.pluginId, f.version, f.values.size());
    s += b;
    for (size_t i = 0; i < f.values.size(); ++i)
    {
        std::snprintf (b, sizeof b, "%4zu  %.9g\n", i, (double) f.values[i]);
        s += b;
    }
    for (const auto& [tag, bytes] : f.chunks)
    {
        std::snprintf (b, sizeof b, "Bloco extra '%s': %zu bytes\n", tag.c_str(), bytes.size());
        s += b;
    }
    return s;
}

} // namespace es3
