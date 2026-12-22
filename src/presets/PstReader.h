// Leitor do recipiente ".pst" (Plug-in Setting do Logic). O formato externo e conhecido por projetos
// abertos; a ordem dos parametros do ES2 dentro dele nao e publica. Por isso o ES3 le e relata o conteudo,
// sem fingir que converteu o som: veja docs/PRESETS.md.
#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace es3
{

struct PstFile
{
    std::uint32_t version = 0, pluginId = 0;
    std::vector<float> values;
    std::vector<std::pair<std::string, std::vector<std::uint8_t>>> chunks;     // blocos extras, preservados
};

bool readPst (const std::uint8_t* data, size_t size, PstFile& out, std::string& error);

// Relatorio em texto com todos os valores crus, para diagnostico e para ampliar a compatibilidade.
std::string describePst (const PstFile&, const std::string& fileName);

} // namespace es3
