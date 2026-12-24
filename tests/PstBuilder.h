// Monta arquivos .pst sinteticos nas tres variantes conhecidas. Todos os valores sao inventados para os testes.
#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace es3::test
{

struct PstBuilder
{
    enum class Format { Little, Big, Oldest };

    std::vector<float> values;                  // values[n + 1] = parametro n do ES2
    float points[16][5] {};                     // X, Y, Pad X, Pad Y, tempo
    std::uint32_t pluginId = 214;
    bool recentBlock = false;                   // acrescenta o bloco "VENV", com o 16o ponto

    explicit PstBuilder (int count = 189) : values ((size_t) count, 0.0f)
    {
        auto& p = *this;
        p[2] = 8; p[4] = 2; p[36] = -6; p[6] = 0;
        p[10] = 2; p[15] = 5; p[20] = 5; p[120] = p[121] = p[122] = 1;
        p[25] = -1; p[27] = p[32] = 1;
        p[108] = 1; p[113] = 20000; p[115] = 1; p[138] = 100;
        p[128] = 1; p[136] = 1; p[151] = 2; p[140] = 3;
        for (int i = 0; i < 6; ++i) p[176 + i] = (float) (20 + i);
        p[174] = -1;
        for (auto& q : points) { q[0] = 2.0f / 3; q[1] = 0.57735f; q[4] = 100; }
        p[22] = 2.0f / 3; p[23] = 0.57735f;
    }

    float& operator[] (int n) { static float unused; return (size_t) n + 1 < values.size() ? values[(size_t) n + 1] : unused; }

    void router (int slot, int source, int target, int via, float low, float high = 0)
    {
        const float v[] = { (float) source, (float) target, (float) via, low, high };
        for (int k = 0; k < 5; ++k) (*this)[37 + 5 * slot + k] = v[k];
    }

    std::vector<std::uint8_t> build (Format format) const
    {
        std::vector<std::uint8_t> f;
        const bool big = format == Format::Big;
        auto put = [&] (std::uint32_t v) { for (int i = 0; i < 4; ++i) f.push_back ((std::uint8_t) (v >> (8 * (big ? 3 - i : i)))); };
        auto putFloat = [&] (float v) { std::uint32_t b; std::memcpy (&b, &v, 4); put (b); };
        auto putText = [&] (std::string s) { f.insert (f.end(), s.begin(), s.end()); };

        const auto body = (std::uint32_t) (24 + 4 * values.size() + 300);
        if (format == Format::Oldest) { put (body + 24); put (1); put (145); putText ("GAMETSPP"); put (pluginId); }
        put (body); put (3); put ((std::uint32_t) values.size());
        putText (format == Format::Oldest ? "GAMEPMAS" : (big ? "EMAGPPST" : "GAMETSPP"));
        put (pluginId);
        for (float v : values) putFloat (v);
        if (pluginId == 214) for (int i = 0; i < 15; ++i) for (float v : points[i]) putFloat (v);
        if (recentBlock)
        {
            putText (big ? "NPAL" : "LAPN"); put (8);
            putText (big ? "VENV" : "VNEV"); put (8 + 4 + 16 * 20); put (16);
            for (const auto& q : points) for (float v : q) putFloat (v);
        }
        return f;
    }
};

} // namespace es3::test
