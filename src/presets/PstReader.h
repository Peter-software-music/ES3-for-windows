// Leitor do recipiente ".pst" (Plug-in Setting do Logic e do GarageBand). So le: nada do arquivo e executado.
// Existem tres variantes, todas aceitas aqui:
//   - "GAMETSPP": numeros com o byte menos significativo primeiro (Macs com processador Intel ou Apple);
//   - "EMAGPPST": o inverso (Macs antigos, PowerPC);
//   - um recipiente antigo dentro de outro ("GAMEPMAS" / "EMAGSAMP"), das primeiras versoes.
// O significado dos numeros esta em Es2Import.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace es3
{

constexpr std::uint32_t kEs2PluginId = 214;

struct PstFile
{
    bool bigEndian = false;
    bool oldest = false;                                                        // recipiente dentro de outro
    std::uint32_t version = 0, pluginId = 0;
    std::vector<float> values;                                                  // como no arquivo; a posicao 0 e reservada
    std::vector<std::array<float, 5>> points;                                   // so ES2: X, Y, Pad X, Pad Y, tempo (ms)
    std::vector<std::pair<std::string, std::vector<std::uint8_t>>> chunks;      // blocos extras, preservados
};

bool readPst (const std::uint8_t* data, size_t size, PstFile& out, std::string& error);

// Relatorio em texto com todos os valores crus, para que nada do arquivo se perca em silencio.
std::string describePst (const PstFile&, const std::string& fileName);

} // namespace es3
