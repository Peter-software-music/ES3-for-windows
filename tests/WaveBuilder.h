// Monta arquivos WAV e AIFF pequenos para testar a importacao de Digiwaves.
#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace es3::test
{

inline void putNumber (std::vector<std::uint8_t>& f, std::uint64_t v, int bytes, bool big)
{
    for (int i = 0; i < bytes; ++i) f.push_back ((std::uint8_t) (v >> (8 * (big ? bytes - 1 - i : i))));
}
inline void putText (std::vector<std::uint8_t>& f, const char* s) { f.insert (f.end(), s, s + 4); }

// bits negativo = ponto flutuante
inline void putSamples (std::vector<std::uint8_t>& f, const std::vector<float>& x, int bits, int channels, bool big)
{
    for (float v : x)
        for (int c = 0; c < channels; ++c)
        {
            const float y = c == 0 ? v : -0.5f * v;             // so o canal esquerdo deve ser lido
            if (bits == -32) { std::uint32_t b; std::memcpy (&b, &y, 4); putNumber (f, b, 4, big); }
            else if (bits == -64) { const double d = y; std::uint64_t b; std::memcpy (&b, &d, 8); putNumber (f, b, 8, big); }
            else if (bits == 8 && ! big) f.push_back ((std::uint8_t) (std::lround (y * 127.0f) + 128));
            else putNumber (f, (std::uint64_t) std::llround ((double) y * (std::pow (2.0, bits - 1) - 1)), bits / 8, big);
        }
}

inline std::vector<std::uint8_t> wavFile (const std::vector<float>& x, int rate, int bits, int channels)
{
    std::vector<std::uint8_t> audio, f;
    putSamples (audio, x, bits, channels, false);
    const int bytes = std::abs (bits) / 8;
    putText (f, "RIFF"); putNumber (f, 36 + audio.size(), 4, false); putText (f, "WAVE");
    putText (f, "fmt "); putNumber (f, 16, 4, false); putNumber (f, bits < 0 ? 3 : 1, 2, false); putNumber (f, (std::uint64_t) channels, 2, false);
    putNumber (f, (std::uint64_t) rate, 4, false); putNumber (f, (std::uint64_t) (rate * bytes * channels), 4, false);
    putNumber (f, (std::uint64_t) (bytes * channels), 2, false); putNumber (f, (std::uint64_t) (8 * bytes), 2, false);
    putText (f, "data"); putNumber (f, audio.size(), 4, false);
    f.insert (f.end(), audio.begin(), audio.end());
    return f;
}

inline std::vector<std::uint8_t> aiffFile (const std::vector<float>& x, int rate, int bits, int channels)
{
    std::vector<std::uint8_t> audio, f;
    putSamples (audio, x, bits, channels, true);
    const bool compressed = bits < 0;
    const size_t common = compressed ? 24 : 18;
    putText (f, "FORM"); putNumber (f, 4 + 8 + common + 8 + 8 + audio.size(), 4, true); putText (f, compressed ? "AIFC" : "AIFF");
    putText (f, "COMM"); putNumber (f, common, 4, true); putNumber (f, (std::uint64_t) channels, 2, true); putNumber (f, x.size(), 4, true);
    putNumber (f, (std::uint64_t) std::abs (bits), 2, true);
    int exponent = 0;
    const double mantissa = std::frexp ((double) rate, &exponent);                      // taxa em 80 bits
    putNumber (f, (std::uint64_t) (exponent - 1 + 16383), 2, true);
    putNumber (f, (std::uint64_t) std::ldexp (mantissa, 32), 4, true); putNumber (f, 0, 4, true);
    if (compressed) { putText (f, bits == -32 ? "fl32" : "fl64"); putNumber (f, 0, 2, true); }
    putText (f, "SSND"); putNumber (f, 8 + audio.size(), 4, true); putNumber (f, 0, 4, true); putNumber (f, 0, 4, true);
    f.insert (f.end(), audio.begin(), audio.end());
    return f;
}

} // namespace es3::test
