// Letras ajustadas ao pixel da tela. Texto pequeno desenhado em posicoes "quebradas" sai borrado; aqui cada letra tem
// os tracos levados para a grade de pixels pelo FreeType, do mesmo modo em todos os sistemas e em qualquer tamanho de janela.
#pragma once

#include <map>

#include <juce_graphics/juce_graphics.h>

namespace ui
{

// Uma fonte TrueType incorporada. Os contornos saem em pixels da tela, com a linha de base em y = 0.
class FontFile
{
public:
    FontFile (const void* data, int size);
    ~FontFile();

    float capHeight() const noexcept { return cap; }              // altura do H, em fracoes do "em"
    bool covers (const juce::String&);

    // emX e emY em pixels da tela (diferentes quando o texto e estreitado para caber). fitted = na grade de pixels
    juce::Path line (const juce::String&, float emX, float emY, bool fitted, float& width);

private:
    struct Glyph { juce::Path shape; float advance = 0.0f; long leftShift = 0, rightShift = 0; };
    const Glyph& glyph (juce::juce_wchar, float emX, float emY, bool fitted);

    struct Library;
    juce::SharedResourcePointer<Library> library;
    struct Face;
    std::unique_ptr<Face> face;
    float cap = 0.7f;
    std::map<std::tuple<juce::juce_wchar, int, int, bool>, Glyph> cache;
};

} // namespace ui
