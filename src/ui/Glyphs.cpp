#include "Glyphs.h"

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H

namespace ui
{

struct FontFile::Library
{
    FT_Library handle = nullptr;
    Library()  { FT_Init_FreeType (&handle); }
    ~Library() { if (handle != nullptr) FT_Done_FreeType (handle); }
};

struct FontFile::Face
{
    FT_Face handle = nullptr;
    ~Face() { if (handle != nullptr) FT_Done_Face (handle); }
};

namespace
{
struct Pen { juce::Path path; };

float px (FT_Pos v) { return (float) v / 64.0f; }

int moveTo  (const FT_Vector* a, void* u) { auto& p = static_cast<Pen*> (u)->path; p.closeSubPath(); p.startNewSubPath (px (a->x), -px (a->y)); return 0; }
int lineTo  (const FT_Vector* a, void* u) { static_cast<Pen*> (u)->path.lineTo (px (a->x), -px (a->y)); return 0; }
int conicTo (const FT_Vector* c, const FT_Vector* a, void* u) { static_cast<Pen*> (u)->path.quadraticTo (px (c->x), -px (c->y), px (a->x), -px (a->y)); return 0; }
int cubicTo (const FT_Vector* c, const FT_Vector* d, const FT_Vector* a, void* u)
{ static_cast<Pen*> (u)->path.cubicTo (px (c->x), -px (c->y), px (d->x), -px (d->y), px (a->x), -px (a->y)); return 0; }
}

FontFile::FontFile (const void* data, int size) : face (std::make_unique<Face>())
{
    if (library->handle == nullptr || FT_New_Memory_Face (library->handle, static_cast<const FT_Byte*> (data), size, 0, &face->handle) != 0) { jassertfalse; return; }
    if (FT_Load_Char (face->handle, 'H', FT_LOAD_NO_SCALE) == 0 && face->handle->units_per_EM > 0)
        cap = (float) face->handle->glyph->metrics.horiBearingY / (float) face->handle->units_per_EM;
}

FontFile::~FontFile() = default;

bool FontFile::covers (const juce::String& s)
{
    if (face->handle == nullptr) return false;
    for (auto p = s.getCharPointer(); ! p.isEmpty();)
        if (const auto c = p.getAndAdvance(); c != ' ' && FT_Get_Char_Index (face->handle, (FT_ULong) c) == 0) return false;
    return true;
}

const FontFile::Glyph& FontFile::glyph (juce::juce_wchar c, float emX, float emY, bool fitted)
{
    const int w = juce::jlimit (64, 64000, juce::roundToInt (emX * 64.0f)), h = juce::jlimit (64, 64000, juce::roundToInt (emY * 64.0f));
    const auto key = std::make_tuple (c, w, h, fitted);
    if (const auto found = cache.find (key); found != cache.end()) return found->second;
    if (cache.size() > 8000) cache.clear();                       // so acontece ao redimensionar a janela muitas vezes

    auto& g = cache[key];
    const int flags = FT_LOAD_NO_BITMAP | (fitted ? FT_LOAD_FORCE_AUTOHINT | FT_LOAD_TARGET_NORMAL : FT_LOAD_NO_HINTING);
    if (face->handle == nullptr || FT_Set_Char_Size (face->handle, w, h, 72, 72) != 0 || FT_Load_Char (face->handle, (FT_ULong) c, flags) != 0) return g;

    auto* slot = face->handle->glyph;
    FT_Outline_Funcs funcs {};
    funcs.move_to = moveTo; funcs.line_to = lineTo; funcs.conic_to = conicTo; funcs.cubic_to = cubicTo;
    Pen pen;
    FT_Outline_Decompose (&slot->outline, &funcs, &pen);
    pen.path.closeSubPath();
    g.shape = std::move (pen.path);
    const float exact = (float) slot->linearHoriAdvance / 65536.0f;
    g.advance = ! fitted ? exact : c == ' ' ? std::ceil (exact) : px (slot->advance.x);      // em letras pequenas, arredondar para baixo juntaria as palavras
    g.leftShift = fitted ? slot->lsb_delta : 0;
    g.rightShift = fitted ? slot->rsb_delta : 0;
    return g;
}

juce::Path FontFile::line (const juce::String& s, float emX, float emY, bool fitted, float& width)
{
    juce::Path all;
    float x = 0.0f;
    long previous = 0;
    bool wordStart = true;
    for (auto p = s.getCharPointer(); ! p.isEmpty();)
    {
        const auto c = p.getAndAdvance();
        const auto& g = glyph (c, emX, emY, fitted);
        if (fitted && c != ' ' && ! wordStart)                    // o ajuste mexe nas laterais das letras: corrige o espaco entre elas
        {
            if (previous - g.leftShift > 32) x -= 1.0f;
            else if (previous - g.leftShift < -31) x += 1.0f;
        }
        previous = g.rightShift;
        wordStart = c == ' ';
        all.addPath (g.shape, juce::AffineTransform::translation (x, 0.0f));
        x += g.advance;
    }
    width = x;
    return all;
}

} // namespace ui
