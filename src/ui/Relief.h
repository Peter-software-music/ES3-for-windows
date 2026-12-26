// Chapas em relevo, calculadas nos pixels da tela: cada uma tem uma forma, uma superficie, uma quina iluminada do alto a
// esquerda e uma sombra. Com elas sao montadas as telas que imitam metal, pedra e reboco (Replicas.cpp).
#pragma once

#include "Theme.h"

namespace ui
{

// Uma forma feita de partes juntadas: o pedaco de borda que cai dentro de outra parte desaparece.
class Outline
{
public:
    struct Line { Point a, b, outA, outB; bool fading = false; };                  // outA e outB: para que lado fica o lado de fora, em cada ponta
    Outline() = default;
    Outline (juce::Path p)                                  { add (std::move (p)); }
    Outline& add (juce::Path p)                             { parts.push_back (std::move (p)); flat.push_back (false); lines.clear(); return *this; }
    Outline& flush (juce::Path p)                           { add (std::move (p)); flat.back() = true; return *this; }      // parte sem quina: a das vizinhas acaba nela aos poucos
    const std::vector<juce::Path>& shapes() const           { return parts; }
    const std::vector<Line>& edge() const;
    juce::Path border() const;                              // so o que aparece
    Rect bounds() const;

private:
    std::vector<juce::Path> parts;
    std::vector<bool> flat;
    mutable std::vector<Line> lines;
};

// Um ladrilho de ruido de 256 x 256 unidades, que se repete sem emenda. Cada oitava e uma grade de pontos sorteados.
class Grain
{
public:
    struct Octave { int across, down; float weight; };
    Grain (float scale, std::initializer_list<Octave>, bool lit, int seed);        // lit: o ruido e um relevo, iluminado do alto a esquerda
    float at (int x, int y) const                           { return tile[(size_t) ((y % n + n) % n * n + (x % n + n) % n)]; }       // -1 a 1
private:
    int n;
    std::vector<float> tile;
};

struct Surface
{
    Point from, to;                                         // os tons vao de um ponto ao outro
    std::vector<std::pair<float, Colour>> tones;
    const Grain* grain = nullptr;
    float strength = 0.0f;
    Surface over (Point a, Point b) const                   { auto s = *this; s.from = a; s.to = b; return s; }
};

struct Rim                                                  // a quina: um chanfro reto ou arredondado
{
    float width = 0.0f, light = 1.0f, dark = 0.9f;
    bool round = false, sunk = false;
    float cool = 0.0f;                                      // quanto o lado escuro puxa para o azul
};

struct Cast { float alpha = 0.0f, blur = 4.0f; Point shift { 2.0f, 2.6f }; };      // sombra: fora de uma chapa alta, dentro de uma rebaixada

void plate (Graphics&, const Outline&, const Surface&, Rim = {}, Cast = {});
void engrave (Graphics&, const juce::Path&, float width = 1.2f, float light = 0.75f, float dark = 0.75f);      // um sulco estreito: some onde corre na direcao da luz

} // namespace ui
