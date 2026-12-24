#include "DigiwaveImport.h"

#include <cctype>
#include <cstring>

#include "../params/Language.h"

namespace es3
{

const std::array<const char*, (size_t) kNumDigiwaves>& es2DigiwaveNames()
{
    // Ordem confirmada comparando nomes de presets, imagens do visor e as proprias ondas (docs/DIGIWAVES.md).
    static const std::array<const char*, (size_t) kNumDigiwaves> names {
        "sine", "glas1", "glas2", "glas3", "orgn1", "wood", "syn1", "syn2", "clav1", "mean1", "vox1", "puls1", "puls2", "saw1", "ring1", "thin1",
        "puls3", "clav2", "cold1", "ring2", "thin2", "sqr1", "low1", "puls4", "mean2", "reed", "puls5", "sax1", "sax2", "saw2", "mean3", "mean4", "vox2",
        "orgn2", "vox3", "vox4", "saw3", "high1", "saw4", "saw5", "saw6", "saw7", "bell1", "bell2", "orgn3", "bell3", "bell4", "bell5", "poor1", "bell6",
        "poor2", "high2", "form1", "form2", "form3", "bell7", "poor3", "dark1", "ring3", "cry1", "pno1", "pno2", "poor4", "sax3", "rubr1", "ring4",
        "pno3", "pno4", "orgn4", "clav3", "mel", "orgn5", "orgn6", "orgn7", "orgn8", "orgn9", "ring5", "soft", "sept", "cold2", "iron", "thin3", "rope",
        "warm", "orgn0", "dark2", "high3", "dark3", "puls6", "vox5", "vox6", "vox7", "bell8", "form4", "form5", "form6", "form7", "form8", "5th",
        "iron2"
    };
    return names;
}

// Correspondencias por semelhanca do espectro (18 faixas, com a intensidade aproximada a que o ouvido percebe).
int nativeForEs2 (int n)
{
    static constexpr std::uint8_t closest[] = {
        0, 1, 90, 29, 52, 89, 18, 19, 18, 23, 36, 37, 18, 17, 17, 42, 37, 24, 75, 36, 25, 83, 23, 37, 79, 70, 82, 36, 22, 18, 90, 17, 75, 50, 17, 36, 18,
        24, 82, 24, 18, 18, 94, 90, 54, 72, 31, 85, 48, 90, 55, 67, 22, 18, 72, 42, 48, 19, 42, 39, 17, 17, 35, 36, 72, 24, 17, 18, 24, 22, 19, 16, 19,
        12, 84, 47, 39, 5, 18, 22, 39, 88, 86, 39, 42, 50, 48, 20, 79, 53, 71, 46, 71, 71, 79, 81, 75, 72, 27, 18
    };
    static_assert (sizeof closest == (size_t) kNumDigiwaves);
    return closest[std::clamp (n, 0, kNumDigiwaves - 1)];
}

int es2ForNative (int n)
{
    static constexpr std::uint8_t closest[] = {
        0, 1, 0, 87, 0, 77, 0, 0, 0, 1, 33, 78, 57, 7, 57, 5, 71, 12, 36, 36, 87, 54, 9, 9, 17, 21, 21, 21, 21, 87, 87, 8, 41, 93, 23, 26, 9, 11, 24, 80,
        26, 19, 27, 10, 19, 63, 91, 8, 54, 93, 89, 89, 40, 89, 7, 50, 77, 43, 7, 98, 5, 1, 4, 57, 87, 7, 57, 51, 47, 77, 25, 90, 11, 63, 11, 35, 14, 12,
        93, 88, 23, 26, 26, 21, 12, 47, 54, 4, 67, 5, 30, 4, 77, 5, 42, 4, 1, 4, 4, 3
    };
    static_assert (sizeof closest == (size_t) kNumDigiwaves);
    return closest[std::clamp (n, 0, kNumDigiwaves - 1)];
}

int es2DigiwaveNumber (const std::string& name)
{
    std::string key;
    for (char c : name.substr (name.find_last_of ("/\\") == std::string::npos ? 0 : name.find_last_of ("/\\") + 1))
    {
        if (c == '.') break;                                    // extensao
        if (std::isalnum ((unsigned char) c)) key += (char) std::tolower ((unsigned char) c);
    }
    auto find = [] (const std::string& text)
    {
        const auto& names = es2DigiwaveNames();
        for (int i = 0; i < kNumDigiwaves; ++i) if (text == names[(size_t) i]) return i;
        return -1;
    };
    if (const int i = find (key); i >= 0) return i;
    // "012 puls2" ou "es2 puls2": numeracao ou nome da colecao antes do nome da onda
    if (key.rfind ("es2", 0) == 0) key.erase (0, 3);
    if (const int i = find (key); i >= 0) return i;
    const auto letters = key.find_first_not_of ("0123456789");
    return letters == std::string::npos || letters == 0 ? -1 : find (key.substr (letters));
}

int basicWaveNumber (const std::string& name)
{
    std::string text = name.substr (name.find_last_of ("/\\") == std::string::npos ? 0 : name.find_last_of ("/\\") + 1), key;
    if (const auto dot = text.find_last_of ('.'); dot != std::string::npos && dot > 0 && text.size() - dot <= 5) text.resize (dot);      // extensao
    for (char c : text) if (std::isalnum ((unsigned char) c)) key += (char) std::tolower ((unsigned char) c);
    if (es2DigiwaveNumber (key) > 0) return -1;

    static const std::vector<const char*> names[] = {                                   // na ordem de BasicWave
        { "sine", "sin", "sinus", "sinusoid", "seno", "senoide" },
        { "triangle", "tri", "triang", "triangular", "triangulo" },
        { "saw", "sawtooth", "sawdown", "serra", "dentedeserra" },
        { "square", "sqr", "sq", "quadrada", "quadrado", "rectangle", "rectangular", "rect" },
        { "pulse", "puls", "pulso", "pulse33" }
    };
    // o que costuma acompanhar o nome: colecao, oscilador, numeracao, nota
    static const std::vector<std::string> before { "es1", "es2", "es3", "efm1", "esmono", "espoly", "esensemble", "esm", "esp", "ese", "logic", "oscillator", "osc1", "osc2", "osc3", "osc", "basic", "classic", "analog", "waveform", "wave", "onda" },
                                          after { "waveform", "wave", "oscillator", "osc", "es1", "es2", "efm1", "c2", "c3", "c4", "mono" };
    for (bool again = true; again;)
    {
        for (int w = 0; w < (int) std::size (names); ++w)
            for (const char* n : names[w]) if (key == n) return w;
        again = false;
        for (const auto& b : before)
            if (! again && key.size() > b.size() && key.compare (0, b.size(), b) == 0) { key.erase (0, b.size()); again = true; }
        if (const auto letters = key.find_first_not_of ("0123456789"); ! again && letters != 0 && letters != std::string::npos) { key.erase (0, letters); again = true; }
        for (const auto& a : after)
            if (! again && key.size() > a.size() && key.compare (key.size() - a.size(), a.size(), a) == 0) { key.resize (key.size() - a.size()); again = true; }
    }
    return -1;
}

// ================================================================================================ leitura
namespace
{
std::uint32_t big (const std::uint8_t* p, int bytes)    { std::uint32_t v = 0; for (int i = 0; i < bytes; ++i) v = v << 8 | p[i]; return v; }
std::uint32_t little (const std::uint8_t* p, int bytes) { std::uint32_t v = 0; for (int i = bytes; --i >= 0;) v = v << 8 | p[i]; return v; }

struct Format { int channels = 0, bits = 0; double rate = 0.0; bool isFloat = false, bigEndian = false, unsigned8 = false; size_t frames = 0; };

float sampleAt (const std::uint8_t* p, const Format& f)
{
    const int bytes = (f.bits + 7) / 8;
    if (f.isFloat && bytes == 8)
    {
        std::uint64_t bits = 0;
        for (int i = 0; i < 8; ++i) bits = bits << 8 | p[f.bigEndian ? i : 7 - i];
        double v;
        std::memcpy (&v, &bits, 8);
        return (float) v;
    }
    const std::uint32_t raw = f.bigEndian ? big (p, bytes) : little (p, bytes);
    if (f.isFloat) { float v; std::memcpy (&v, &raw, 4); return v; }
    if (bytes == 1 && f.unsigned8) return ((float) raw - 128.0f) / 128.0f;
    return (float) (std::int32_t) (raw << (32 - 8 * bytes)) * (1.0f / 2147483648.0f);
}
}

bool readWaveFile (const std::uint8_t* data, size_t size, WaveFile& out, std::string& error)
{
    out = {};
    auto is = [&] (size_t at, const char* tag) { return at + 4 <= size && std::memcmp (data + at, tag, 4) == 0; };
    const bool wav = is (0, "RIFF") && is (8, "WAVE"), aiff = is (0, "FORM") && (is (8, "AIFF") || is (8, "AIFC"));
    if (! wav && ! aiff) { error = tr ("não é um arquivo WAV nem AIFF", "not a WAV or AIFF file"); return false; }

    Format f;
    f.bigEndian = aiff;
    const std::uint8_t* audio = nullptr;
    size_t audioSize = 0;
    bool supported = true;
    for (size_t at = 12; at + 8 <= size;)
    {
        const std::uint8_t* body = data + at + 8;
        const size_t left = size - at - 8, length = wav ? little (data + at + 4, 4) : big (data + at + 4, 4), n = std::min (length, left);
        if (wav && is (at, "fmt ") && n >= 16)
        {
            std::uint32_t tag = little (body, 2);
            if (tag == 0xFFFE && n >= 26) tag = little (body + 24, 2);
            f.channels = (int) little (body + 2, 2); f.rate = little (body + 4, 4); f.bits = (int) little (body + 14, 2);
            f.isFloat = tag == 3; f.unsigned8 = true;
            supported = tag == 1 || tag == 3;
        }
        else if (wav && is (at, "data")) { audio = body; audioSize = n; }
        else if (aiff && is (at, "COMM") && n >= 18)
        {
            f.channels = (int) big (body, 2); f.frames = big (body + 2, 4); f.bits = (int) big (body + 6, 2);
            const int exponent = (int) (big (body + 8, 2) & 0x7fff) - 16383;                        // numero de 80 bits
            f.rate = std::ldexp ((double) big (body + 10, 4), exponent - 31) + std::ldexp ((double) big (body + 14, 4), exponent - 63);
            if (n >= 22 && is (8, "AIFC"))
            {
                const std::string kind ((const char*) body + 18, 4);
                if (kind == "sowt") f.bigEndian = false;
                else if (kind == "fl32" || kind == "FL32" || kind == "fl64" || kind == "FL64") f.isFloat = true;
                else supported = kind == "NONE" || kind == "twos";
            }
        }
        else if (aiff && is (at, "SSND") && n >= 8)
        {
            const size_t skip = std::min ((size_t) big (body, 4), n - 8);
            audio = body + 8 + skip; audioSize = n - 8 - skip;
        }
        if (length > left) break;
        at += 8 + length + (length & 1);
    }

    const int bytes = (f.bits + 7) / 8;
    if (audio == nullptr || f.channels < 1 || f.channels > 64 || ! (f.rate >= 1000.0 && f.rate <= 1.0e6) || bytes < 1 || (f.isFloat ? bytes != 4 && bytes != 8 : bytes > 4))
        supported = false;
    if (! supported) { error = tr ("formato de áudio não reconhecido", "unsupported audio format"); return false; }

    const size_t frame = (size_t) (bytes * f.channels);
    size_t frames = audioSize / frame;
    if (aiff) frames = std::min (frames, f.frames);
    if (frames > kMaxCycleLength)
    {
        error = tr ("é uma gravação longa; uma Digiwave é um único ciclo, com até 16384 amostras", "it is a long recording; a Digiwave is a single cycle of up to 16384 samples");
        return false;
    }
    if (frames < 8) { error = tr ("tem menos de 8 amostras", "it has fewer than 8 samples"); return false; }
    out.sampleRate = f.rate;
    for (size_t i = 0; i < frames; ++i)
    {
        const float v = sampleAt (audio + i * frame, f);
        out.samples.push_back (std::isfinite (v) ? std::clamp (v, -16.0f, 16.0f) : 0.0f);
    }
    return true;
}

// ================================================================================================ analise
bool analyseWave (const WaveFile& file, const std::string& name, DigiwaveSource& out, std::string& error)
{
    const auto& x = file.samples;
    const int n = (int) x.size();
    out = {};
    out.name = name;

    // Normalmente o arquivo inteiro e um ciclo. Um do3 (261,63 Hz) cortado na amostra mais proxima, como nas ondas do
    // ES2, tem um periodo que nao e inteiro: usar o valor exato evita um degrau na emenda.
    double period = n;
    for (int m = 1; m <= 4; ++m)
    {
        const double c4 = file.sampleRate / (noteToHz (60) * m);
        if (std::fabs (c4 - n) <= 1.0) { period = c4; break; }
    }
    const int harmonics = std::min (kDigiHarmonics, (int) std::ceil (period / 2) - 1);
    if (harmonics < 1) { error = tr ("tem poucas amostras", "it has too few samples"); return false; }

    // Minimos quadrados: nivel continuo + seno e cosseno de cada harmonico. Com periodo inteiro isto e a transformada
    // de Fourier comum; com periodo fracionario, corrige as amostras que faltam ou sobram.
    const int size = 2 * harmonics + 1;
    std::vector<double> basis ((size_t) (size * n)), a ((size_t) (size * size)), b ((size_t) size);
    auto B = [&] (int k, int i) -> double& { return basis[(size_t) (k * n + i)]; };
    auto A = [&] (int i, int j) -> double& { return a[(size_t) (i * size + j)]; };
    for (int i = 0; i < n; ++i)
    {
        B (0, i) = 1.0;
        for (int k = 1; k <= harmonics; ++k)
        {
            const double angle = 2.0 * kPi * std::fmod ((double) k * i / period, 1.0);
            B (2 * k - 1, i) = std::cos (angle);
            B (2 * k, i) = std::sin (angle);
        }
    }
    for (int i = 0; i < size; ++i)
    {
        for (int j = 0; j <= i; ++j) { double s = 0; for (int t = 0; t < n; ++t) s += B (i, t) * B (j, t); A (i, j) = s; }
        A (i, i) += 1.0e-9 * n;
        for (int t = 0; t < n; ++t) b[(size_t) i] += B (i, t) * x[(size_t) t];
    }
    for (int i = 0; i < size; ++i)                              // Cholesky: A = L L'
        for (int j = 0; j <= i; ++j)
        {
            double s = A (i, j);
            for (int k = 0; k < j; ++k) s -= A (i, k) * A (j, k);
            A (i, j) = i == j ? std::sqrt (std::max (s, 1.0e-12)) : s / A (j, j);
        }
    for (int i = 0; i < size; ++i) { for (int k = 0; k < i; ++k) b[(size_t) i] -= A (i, k) * b[(size_t) k]; b[(size_t) i] /= A (i, i); }
    for (int i = size; --i >= 0;)  { for (int k = i + 1; k < size; ++k) b[(size_t) i] -= A (k, i) * b[(size_t) k]; b[(size_t) i] /= A (i, i); }

    double energy = 0;
    for (int k = 1; k <= harmonics; ++k)
    {
        out.c[(size_t) k] = b[(size_t) (2 * k - 1)];
        out.s[(size_t) k] = b[(size_t) (2 * k)];
        energy += out.c[(size_t) k] * out.c[(size_t) k] + out.s[(size_t) k] * out.s[(size_t) k];
    }
    if (energy < 1.0e-10) { error = tr ("está em silêncio", "it is silent"); return false; }
    out.harmonics = harmonics;
    return true;
}

// ================================================================================================ conjunto do ES2
bool looksLikeEs2Set (const std::vector<std::string>& names)
{
    std::array<bool, (size_t) kNumDigiwaves> found {};
    for (const auto& n : names) if (const int i = es2DigiwaveNumber (n); i >= 0) found[(size_t) i] = true;
    return std::count (found.begin(), found.end(), true) >= 60;
}

int arrangeAsEs2 (std::vector<DigiwaveSource>& waves)
{
    std::vector<DigiwaveSource> sorted ((size_t) kNumDigiwaves);
    for (auto& w : waves)
        if (const int i = es2DigiwaveNumber (w.name); i >= 0) { sorted[(size_t) i] = std::move (w); sorted[(size_t) i].name = es2DigiwaveNames()[(size_t) i]; }
    int missing = 0;
    for (int i = 0; i < kNumDigiwaves; ++i)
        if (sorted[(size_t) i].name.empty()) { sorted[(size_t) i] = nativeDigiwaves()[(size_t) nativeForEs2 (i)]; ++missing; }
    waves = std::move (sorted);
    return missing;
}

} // namespace es3
