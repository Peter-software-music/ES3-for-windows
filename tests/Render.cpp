// Toca presets sem interface e grava arquivos WAV: es3_render <arquivo .es3 ou .es3bank> <pasta> [taxa] [parte] [partes]
// "parte" e "partes" dividem o trabalho entre varios processos (por exemplo 1 4, 2 4, 3 4 e 4 4).
// Usado para demonstracoes sonoras e para conferir volume, picos e duracao dos presets de fabrica.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "dsp/Engine.h"
#include "presets/Preset.h"

namespace
{
struct Event { double time; int note; float velocity; };        // velocity 0 = soltar

void add (std::vector<Event>& e, double at, double length, int note, float velocity)
{
    e.push_back ({ at, note, velocity });
    e.push_back ({ at + length, note, 0.0f });
}

// Uma frase curta adequada ao tipo de som: linha grave, melodia ligada ou acordes.
std::vector<Event> phrase (const es3::Preset& p)
{
    std::vector<Event> e;
    const bool bass = p.name.find ("Baixo") != std::string::npos, mono = p.patch.i (es3::P::KeyMode) != 0;
    if (p.category == "Ondas puras") add (e, 0.0, 2.0, 60, 1.0f);
    else if (bass)
    {
        const int line[] = { 36, 43, 48, 36, 39, 41, 43, 34 };
        for (int i = 0; i < 8; ++i) add (e, 0.375 * i, i % 3 == 0 ? 0.40 : 0.30, line[i], i % 2 == 0 ? 1.0f : 0.7f);
    }
    else if (mono)
    {
        const int line[] = { 60, 67, 65, 63, 72, 70, 67 };
        const double at[] = { 0, 0.75, 1.0, 1.25, 1.5, 2.5, 2.75 }, length[] = { 0.8, 0.3, 0.3, 0.3, 1.05, 0.3, 1.0 };
        for (int i = 0; i < 7; ++i) add (e, at[i], length[i], line[i], 0.85f);
    }
    else
    {
        const int first[] = { 48, 60, 64, 67 }, second[] = { 45, 60, 64, 69 };
        for (int n : first)  add (e, 0.0, 1.9, n, 0.85f);
        for (int n : second) add (e, 2.0, 1.9, n, 0.65f);
    }
    std::stable_sort (e.begin(), e.end(), [] (const Event& a, const Event& b) { return a.time < b.time; });
    return e;
}

bool writeWav (const std::filesystem::path& file, const std::vector<float>& interleaved, int rate)
{
    std::ofstream out (file, std::ios::binary);
    auto u32 = [&] (std::uint32_t v) { out.write (reinterpret_cast<const char*> (&v), 4); };
    auto u16 = [&] (std::uint16_t v) { out.write (reinterpret_cast<const char*> (&v), 2); };
    const auto bytes = (std::uint32_t) (interleaved.size() * 4);
    out.write ("RIFF", 4); u32 (36 + bytes); out.write ("WAVEfmt ", 8); u32 (16);
    u16 (3); u16 (2); u32 ((std::uint32_t) rate); u32 ((std::uint32_t) rate * 8); u16 (8); u16 (32);      // ponto flutuante, estereo
    out.write ("data", 4); u32 (bytes);
    out.write (reinterpret_cast<const char*> (interleaved.data()), bytes);
    return out.good();
}
}

int main (int argc, char** argv)
{
    if (argc < 3) { std::puts ("uso: es3_render <arquivo .es3 ou .es3bank> <pasta> [taxa] [parte] [partes]"); return 2; }
    const int rate = argc > 3 ? std::max (8000, std::atoi (argv[3])) : 48000;
    const int parts = argc > 5 ? std::max (1, std::atoi (argv[5])) : 1, part = argc > 5 ? std::atoi (argv[4]) - 1 : 0;
    std::ifstream in (argv[1], std::ios::binary);
    std::stringstream text;
    text << in.rdbuf();
    std::string error;
    const auto presets = es3::readPresets (text.str(), error);
    if (presets.empty()) { std::fprintf (stderr, "%s\n", error.c_str()); return 1; }
    const std::filesystem::path folder (argv[2]);
    std::filesystem::create_directories (folder);

    es3::Engine engine;
    int index = 0;
    for (const auto& p : presets)
    {
        if (index++ % parts != part) continue;
        engine.setPatch (p.patch);
        engine.prepare (rate);
        engine.setTempo (120.0);
        const auto events = phrase (p);
        const double end = events.back().time + 2.0;
        const int total = (int) (end * rate);
        std::vector<float> l ((size_t) total), r ((size_t) total), mix ((size_t) total * 2);
        size_t next = 0;
        for (int at = 0; at < total;)
        {
            while (next < events.size() && (int) (events[next].time * rate) <= at)
            {
                const auto& e = events[next++];
                if (e.velocity > 0.0f) engine.noteOn (e.note, e.velocity); else engine.noteOff (e.note);
            }
            const int until = next < events.size() ? std::min (total, (int) (events[next].time * rate)) : total;
            const int n = std::min (512, until - at);
            engine.render (l.data() + at, r.data() + at, n);
            at += n;
        }
        for (int i = 0; i < total; ++i) { mix[(size_t) i * 2] = l[(size_t) i]; mix[(size_t) i * 2 + 1] = r[(size_t) i]; }
        char name[16];
        std::snprintf (name, sizeof name, "%03d", index);
        if (! writeWav (folder / (std::string (name) + ".wav"), mix, rate)) { std::fprintf (stderr, "erro ao gravar\n"); return 1; }
        std::printf ("%s\t%s\t%s\n", name, p.category.c_str(), p.name.c_str());
    }
    return 0;
}
