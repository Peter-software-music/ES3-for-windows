#include "Theme.h"

#include <array>
#include <map>

#include "ES3Assets.h"
#include "Glyphs.h"
#include "Modern.h"

namespace ui
{

using juce::AffineTransform;
using juce::ColourGradient;
using juce::Path;

// ==================================================================== skins
namespace
{
Skin current = Skin::Classic;

Palette classicPalette()
{
    Palette p;
    p.glassTop = Colour (0xff010c11);  p.glassMid = Colour (0xff021b27);  p.glassLow = Colour (0xff04293a);
    p.glassEdge = Colour (0xff4c7482); p.glassRim = Colour (0xfff3f7f8);
    p.glyph = Colour (0xff347389);     p.lit = Colour (0xff86d036);
    p.wire = Colour (0xff4b7785);      p.node = Colour (0xff6c9cab);      p.axis = Colour (0xffe2e33c);
    p.shutter = Colour (0xff2c4a66);   p.shutterEdge = Colour (0xff8fa2b2);
    p.horn = Colour (0xff1c7f9a);

    p.bandTop = Colour (0xff02100f);   p.bandMid = Colour (0xff011b26);   p.bandLow = Colour (0xff001c29);
    p.strip = Colour (0xff05708a);     p.title = Colour (0xff0f6a7e);     p.titleInk = Colour (0xff03242f);
    p.box = Colour (0xff011c28);       p.boxText = Colour (0xffd2e2e8);   p.boxDim = Colour (0xff50727e);
    p.wellBack = Colour (0xff021821);  p.rung = Colour (0xff1f6375);
    p.plateOn = Colour (0xffa6c8d2);   p.plateOnInk = Colour (0xff04202b);
    p.plateOff = Colour (0xff04212d);  p.plateOffInk = Colour (0xff2b7b8f); p.plateFrame = Colour (0xff1f5b6b);

    p.value = Colour (0xffee9238);     p.valueLight = Colour (0xfffbd3a2);
    p.track = Colour (0xff1f4d5a);
    p.lcdBack = Colour (0xff050d0a);   p.lcdText = Colour (0xffe2e33c);          // na skin escura, os visores sao os mesmos
    p.on = Colour (0xff7bdc2c);        p.off = Colour (0xff3b4e57);     p.accent = Colour (0xff9be04a);
    return p;
}

// O claro e o escuro trocam de lugar: a chapa usa os azuis dos mostradores, e os mostradores usam os tons da chapa.
Palette darkPalette()
{
    Palette p;
    p.glassTop = Colour (0xff9fb0b7);  p.glassMid = Colour (0xffc3cfd4);  p.glassLow = Colour (0xffd9e2e5);
    p.glassEdge = Colour (0xff03080c); p.glassRim = Colour (0xff4f7284);
    p.glyph = Colour (0xff5c8090);     p.lit = Colour (0xff2f9a12);
    p.wire = Colour (0xff6d8d99);      p.node = Colour (0xff3f6878);      p.axis = Colour (0xff1f3b47);
    p.shutter = Colour (0xff1d3442);   p.shutterEdge = Colour (0xff6d8b9a);
    p.horn = Colour (0xff6fa3b4);

    p.bandTop = Colour (0xff9aacb3);   p.bandMid = Colour (0xffbccacf);   p.bandLow = Colour (0xffc6d2d6);
    p.strip = Colour (0xff6fa2b2);     p.title = Colour (0xff7fa9b7);     p.titleInk = Colour (0xff0a2833);
    p.box = Colour (0xffe3eaec);       p.boxText = Colour (0xff0e2a36);   p.boxDim = Colour (0xff8ba0a9);
    p.wellBack = Colour (0xffa9bbc2);  p.rung = Colour (0xff6f909d);
    p.plateOn = Colour (0xff17303d);   p.plateOnInk = Colour (0xffd9e6ea);
    p.plateOff = Colour (0xffb9c8cd);  p.plateOffInk = Colour (0xff3d6474); p.plateFrame = Colour (0xff6d8f9c);

    p.value = Colour (0xff86d036);     p.valueLight = Colour (0xffd5f5a8);
    p.track = Colour (0xff35596a);
    p.lcdBack = Colour (0xff050d0a);   p.lcdText = Colour (0xffe2e33c);
    p.on = Colour (0xff7bdc2c);        p.off = Colour (0xff4c6879);     p.accent = Colour (0xff9be04a);
    return p;
}

// Grafite, com os valores em azul-gelo e as luzes em laranja.
Palette modernPalette()
{
    Palette p;
    p.glassTop = Colour (0xff06090d);  p.glassMid = Colour (0xff0a0e14);  p.glassLow = Colour (0xff10161e);
    p.glassEdge = Colour (0xff05070a); p.glassRim = Colour (0xff39444f);
    p.glyph = Colour (0xff61717f);     p.lit = Colour (0xff6fd3ff);
    p.wire = Colour (0xff33414e);      p.node = Colour (0xff8296a6);      p.axis = Colour (0xff9fb3c2);
    p.shutter = Colour (0xff1c2229);   p.shutterEdge = Colour (0xff3f4b57);
    p.horn = Colour (0xff25455a);

    p.bandTop = Colour (0xff05070a);   p.bandMid = Colour (0xff090c11);   p.bandLow = Colour (0xff0b0f15);
    p.strip = Colour (0xff16222d);     p.title = Colour (0xff1a2631);     p.titleInk = Colour (0xff8fb3ca);
    p.box = Colour (0xff0a0e14);       p.boxText = Colour (0xffdbe8f2);   p.boxDim = Colour (0xff55636f);
    p.wellBack = Colour (0xff080c11);  p.rung = Colour (0xff233442);
    p.plateOn = Colour (0xff1d6f9c);   p.plateOnInk = Colour (0xffffffff);
    p.plateOff = Colour (0xff10161d);  p.plateOffInk = Colour (0xff7d93a4); p.plateFrame = Colour (0xff2b3946);

    p.value = Colour (0xff4cc2f8);     p.valueLight = Colour (0xffc9edff);
    p.track = Colour (0xff29323c);
    p.lcdBack = Colour (0xff05080b);   p.lcdText = Colour (0xff8fdcff);
    p.on = Colour (0xffff7a45);        p.off = Colour (0xff596673);     p.accent = Colour (0xff6fd3ff);
    return p;
}

float luminance (Colour c) { return (0.299f * c.getRed() + 0.587f * c.getGreen() + 0.114f * c.getBlue()) / 255.0f; }

struct Stop { float at; juce::uint32 colour; };

template <size_t N> Colour along (const Stop (&stops)[N], float t, juce::uint8 alpha)
{
    size_t i = 0;
    while (i + 2 < N && stops[i + 1].at <= t) ++i;
    const float u = juce::jlimit (0.0f, 1.0f, (t - stops[i].at) / (stops[i + 1].at - stops[i].at));
    return Colour (stops[i].colour).interpolatedWith (Colour (stops[i + 1].colour), u).withAlpha (alpha);
}
}

const Palette& look()
{
    static const Palette classic = classicPalette(), night = darkPalette(), modern = modernPalette();
    return current == Skin::Classic ? classic : current == Skin::Dark ? night : modern;
}

Skin skinInUse()            { return current; }
void setSkin (Skin s)       { current = s; }

// Mantem a ordem do claro para o escuro, e com ela o relevo; so troca a faixa de tons.
Colour metal (juce::uint32 argb)
{
    const Colour c (argb);
    if (current == Skin::Classic) return c;
    static const Stop graphite[] = { { 0.0f, 0xff020304 }, { 0.15f, 0xff06080a }, { 0.35f, 0xff0c0f13 }, { 0.48f, 0xff12161b }, { 0.60f, 0xff171c22 },
                                     { 0.70f, 0xff1c2229 }, { 0.80f, 0xff232a33 }, { 0.90f, 0xff303a45 }, { 1.0f, 0xff55636f } };
    if (current == Skin::Modern) return along (graphite, luminance (c), c.getAlpha());
    static const Stop ramp[] = { { 0.0f, 0xff010406 }, { 0.15f, 0xff040a0f }, { 0.35f, 0xff0a141c }, { 0.48f, 0xff0f1d27 }, { 0.60f, 0xff14252f },
                                 { 0.70f, 0xff1a2f3b }, { 0.80f, 0xff223a48 }, { 0.90f, 0xff304d5d }, { 1.0f, 0xff5b7f92 } };
    return along (ramp, luminance (c), c.getAlpha());
}

// Textos: o escuro vira claro.
Colour ink (juce::uint32 argb)
{
    const Colour c (argb);
    if (current == Skin::Classic) return c;
    static const Stop light[] = { { 0.0f, 0xffe6edf3 }, { 0.22f, 0xffcdd7df }, { 0.38f, 0xffa5b3bf }, { 0.55f, 0xff7c8a96 }, { 0.75f, 0xff586571 }, { 1.0f, 0xff37424c } };
    if (current == Skin::Modern) return along (light, luminance (c), c.getAlpha());
    static const Stop ramp[] = { { 0.0f, 0xffe3ecf0 }, { 0.22f, 0xffc9d8df }, { 0.38f, 0xffa3b9c4 }, { 0.55f, 0xff7c95a2 }, { 0.75f, 0xff56707e }, { 1.0f, 0xff34505f } };
    return along (ramp, luminance (c), c.getAlpha());
}

// ==================================================================== texto
namespace
{
struct Faces
{
    struct Entry { std::unique_ptr<FontFile> file; juce::Typeface::Ptr typeface; float heightPerCap = 2.0f; };
    std::array<Entry, 11> face;

    Faces()
    {
        load (Face::Label, ES3Assets::SairaCondensedMedium_ttf, ES3Assets::SairaCondensedMedium_ttfSize);
        load (Face::Small, ES3Assets::SairaSemiCondensedMedium_ttf, ES3Assets::SairaSemiCondensedMedium_ttfSize);
        load (Face::Heavy, ES3Assets::SairaCondensedBold_ttf, ES3Assets::SairaCondensedBold_ttfSize);
        load (Face::Lcd, ES3Assets::ShareTechRegular_ttf, ES3Assets::ShareTechRegular_ttfSize);
        load (Face::Vector, ES3Assets::Vera_ttf, ES3Assets::Vera_ttfSize);
        load (Face::VectorBold, ES3Assets::VeraBd_ttf, ES3Assets::VeraBd_ttfSize);
        load (Face::Ui, ES3Assets::InterMedium_ttf, ES3Assets::InterMedium_ttfSize);
        load (Face::UiBold, ES3Assets::InterSemiBold_ttf, ES3Assets::InterSemiBold_ttfSize);
        load (Face::Book, ES3Assets::FiraSansRegular_ttf, ES3Assets::FiraSansRegular_ttfSize);
        load (Face::BookBold, ES3Assets::FiraSansMedium_ttf, ES3Assets::FiraSansMedium_ttfSize);
        load (Face::Title, ES3Assets::K2DBold_ttf, ES3Assets::K2DBold_ttfSize);
    }

    void load (Face f, const char* data, int size)
    {
        auto& e = face[(size_t) f];
        e.file = std::make_unique<FontFile> (data, size);
        e.typeface = juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (juce::Font (juce::FontOptions (e.typeface).withHeight (100.0f)), "H", 0.0f, 0.0f);
        Path p;
        glyphs.createPath (p);
        if (p.getBounds().getHeight() > 1.0f) e.heightPerCap = 100.0f / p.getBounds().getHeight();
    }
};

Faces::Entry& faceData (Face f)
{
    const juce::SharedResourcePointer<Faces> faces;
    return faces->face[(size_t) f];
}

constexpr float kBigText = 34.0f;          // pixels: daqui para cima o ajuste a grade nao faz diferenca
}

juce::Font font (Face f, float cap)
{
    const auto& d = faceData (f);
    return juce::Font (juce::FontOptions (d.typeface).withHeight (cap * d.heightPerCap));
}

float textWidth (const String& s, float cap, Face f)
{
    auto& file = *faceData (f).file;
    if (! file.covers (s)) return juce::GlyphArrangement::getStringWidth (font (f, cap), s);
    const float em = cap / file.capHeight();
    float w = 0.0f;
    file.line (s, em * 16.0f, em * 16.0f, false, w);
    return w / 16.0f;
}

void text (Graphics& g, const String& s, Point c, float cap, Colour colour, Face f, Align align, float degrees, float room)
{
    if (s.isEmpty()) return;
    auto& file = *faceData (f).file;
    const auto origin = [align] (float w) { return align == Align::Left ? 0.0f : (align == Align::Centre ? -0.5f * w : -w); };
    g.setColour (colour);

    if (! file.covers (s))                                          // nomes em outros alfabetos: fontes do sistema
    {
        const auto ft = font (f, cap);
        const float w = juce::GlyphArrangement::getStringWidth (ft, s), squeeze = room > 0.0f && w > room ? room / w : 1.0f;
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (ft, s, origin (w), 0.5f * cap);
        glyphs.draw (g, AffineTransform::scale (squeeze, 1.0f).rotated (juce::degreesToRadians (degrees)).translated (c.x, c.y));
        return;
    }

    const float k = Pixels (g).k;
    const bool straight = degrees == 0.0f;
    const float height = straight ? std::max (4.0f, std::round (cap * k)) : cap * k;
    const float em = height / file.capHeight();
    float w = 0.0f, emX = em;
    auto shape = file.line (s, em, em, straight && height < kBigText, w);
    for (int tries = 0; room > 0.0f && w > room * k && tries < 4; ++tries)              // o ajuste arredonda as larguras: tenta de novo
    {
        emX *= std::min (0.98f, room * k / w);
        shape = file.line (s, emX, em, straight && height < kBigText, w);
    }
    auto place = AffineTransform::translation (origin (w), 0.5f * height);
    if (straight) place = AffineTransform::translation (std::round (c.x * k + origin (w)), std::round (c.y * k + 0.5f * height));
    else          place = place.rotated (juce::degreesToRadians (degrees)).translated (c.x * k, c.y * k);
    g.fillPath (shape, place.scaled (1.0f / k));
}

float paragraph (Graphics& g, const String& s, Rect area, float cap, float lineHeight, Colour colour, Face f, bool paint)
{
    float y = area.getY() + 0.5f * lineHeight;
    auto write = [&] (const String& line) { if (paint) text (g, line, { area.getX(), y }, cap, colour, f, Align::Left, 0.0f, area.getWidth()); y += lineHeight; };
    for (const auto& block : juce::StringArray::fromLines (s))
    {
        String line;
        for (const auto& word : juce::StringArray::fromTokens (block, " ", ""))
        {
            const auto longer = line.isEmpty() ? word : line + " " + word;
            if (line.isNotEmpty() && textWidth (longer, cap, f) * 1.03f > area.getWidth()) { write (line); line = word; }
            else line = longer;
        }
        if (line.isEmpty()) y += 0.55f * lineHeight; else write (line);          // linha vazia: meio espaco
    }
    return y - area.getY() - 0.5f * lineHeight;
}

float paragraphHeight (const String& s, float width, float cap, float lineHeight, Face f)
{
    juce::Image dummy (juce::Image::ARGB, 1, 1, true, juce::SoftwareImageType());
    Graphics g (dummy);
    return paragraph (g, s, { 0, 0, width, 0 }, cap, lineHeight, {}, f, false) + lineHeight;
}

// ==================================================================== formas basicas
Point polar (Point c, float r, float degrees)
{
    const float a = juce::degreesToRadians (degrees);
    return { c.x + r * std::sin (a), c.y - r * std::cos (a) };
}

Point turned (Point p, Point c, float degrees) { return p.transformedBy (AffineTransform::rotation (juce::degreesToRadians (degrees), c.x, c.y)); }

void arc (Graphics& g, Point c, float r, float from, float to, float thickness, Colour colour, bool rounded)
{
    if (std::fabs (to - from) < 0.2f) return;
    Path p;
    p.addCentredArc (c.x, c.y, r, r, 0.0f, juce::degreesToRadians (from), juce::degreesToRadians (to), true);
    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, rounded ? juce::PathStrokeType::rounded : juce::PathStrokeType::butt));
}

juce::Path superEllipse (Point c, float rx, float ry, float power)
{
    Path p;
    constexpr int steps = 240;
    for (int i = 0; i < steps; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / steps, co = std::cos (a), si = std::sin (a);
        const float x = c.x + rx * std::copysign (std::pow (std::fabs (co), 2.0f / power), co);
        const float y = c.y + ry * std::copysign (std::pow (std::fabs (si), 2.0f / power), si);
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    p.closeSubPath();
    return p;
}

// ==================================================================== pecas calculadas ponto a ponto
namespace
{
float smooth (float a, float b, float x)
{
    const float t = juce::jlimit (0.0f, 1.0f, (x - a) / (b - a));
    return t * t * (3.0f - 2.0f * t);
}

struct Paint                // cor acumulada, premultiplicada pelo alfa
{
    float r = 0, g = 0, b = 0, a = 0;

    void over (juce::uint32 rgb, float alpha)
    {
        alpha = juce::jlimit (0.0f, 1.0f, alpha);
        const float keep = 1.0f - alpha, m = alpha / 255.0f;
        r = r * keep + m * (float) ((rgb >> 16) & 255u);
        g = g * keep + m * (float) ((rgb >> 8) & 255u);
        b = b * keep + m * (float) (rgb & 255u);
        a = a * keep + alpha;
    }
    void over (float grey, float alpha)                                    // cinza azulado, 0 a 1
    {
        const float v = juce::jlimit (0.0f, 1.0f, grey);
        over (juce::Colour::fromFloatRGBA (v * 0.985f, v * 0.99f, std::min (1.0f, v * 1.035f + 0.004f), 1.0f).getARGB(), alpha);
    }
};

enum class Part { RingBody, RingCap, FlatFace, DialShadow, DialCap, Sphere, LightOn, LightOff, Disc };

using Shade = Paint (*) (float x, float y, float size);

// Luz vinda da esquerda e um pouco de cima: 1 = de frente para ela, -1 = de costas.
float facing (float x, float y, float r) { return r > 0.0001f ? -(0.88f * x + 0.475f * y) / r : 0.0f; }

// Sombra do cone, que cai para baixo e para a direita; mais escura junto das duas bordas, como no original.
float castShadow (float x, float y, float cone, float length)
{
    const float along = (x + y) * 0.7071f, side = std::fabs (x - y) * 0.7071f;
    if (along <= 0.0f || along > length) return 0.0f;
    const float half = cone * (1.0f - 0.16f * along / length);
    const float inside = 1.0f - smooth (half - 2.6f, half + 0.9f, side);
    const float fade = 1.0f - smooth (0.42f * length, length, along);
    return inside * fade * (0.66f + 0.34f * smooth (0.30f * cone, 0.92f * cone, side));
}

float coneTone (float x, float y, float r, float inner, float outer)
{
    static const std::pair<float, float> tone[] = { { -1.0f, 0.20f }, { -0.75f, 0.27f }, { -0.35f, 0.45f }, { 0.05f, 0.66f }, { 0.40f, 0.80f }, { 0.72f, 0.93f }, { 0.92f, 1.0f }, { 1.0f, 1.0f } };
    const float c = facing (x, y, r);
    size_t i = 0;
    while (i + 2 < std::size (tone) && tone[i + 1].first <= c) ++i;
    const float u = juce::jlimit (0.0f, 1.0f, (c - tone[i].first) / (tone[i + 1].first - tone[i].first));
    const float base = tone[i].second + u * (tone[i + 1].second - tone[i].second);
    const float depth = juce::jlimit (0.0f, 1.0f, (r - inner) / (outer - inner));       // 0 no topo, 1 na base
    return base * (0.90f + 0.10f * depth) + 0.02f * (1.0f - depth);
}

void cone (Paint& p, float x, float y, float outer, float top)
{
    const float r = std::sqrt (x * x + y * y);
    if (r > outer) return;
    p.over (coneTone (x, y, r, top, outer), 1.0f);
    if (r < top + 0.9f) p.over (0.70f + 0.16f * facing (x, y, r), 0.85f);                // quina entre o cone e o topo
    if (r < top) p.over (0.665f - 0.0032f * (x + y), 1.0f);
}

// Nos macros o botao tem metade do tamanho: o sulco e a sombra encolhem junto; aros e contornos continuam com um pixel.
float ringScale (float size) { return size < 14.0f ? size / 19.5f : 1.0f; }

// ---- aro e sulco. size = raio do sulco
Paint ringBody (float x, float y, float size)
{
    Paint p;
    const float r = std::sqrt (x * x + y * y), c = facing (x, y, r), scale = ringScale (size);
    p.over (0x000000u, 0.34f * castShadow (x, y, size * 0.66f, size + 10.0f * scale) * smooth (size - 1.0f, size + 1.0f, r));       // sombra na chapa
    if (r < size + 1.5f)
    {
        p.over (nightSkin() ? 0x05090du : 0x3e7287u, juce::jlimit (0.0f, 1.0f, 0.30f + 0.85f * c) * (r > size + 0.5f ? 1.0f : 0.0f));                 // contorno do lado da luz
        p.over (nightSkin() ? 0x6b8c9du : 0xffffffu, juce::jlimit (0.0f, 1.0f, 0.10f - 1.05f * c) * (r > size + 0.5f ? 0.9f : 0.0f));             // fio claro do lado oposto
    }
    if (r > size + 0.5f) return p;
    p.over (0.955f - 0.05f * (1.0f - c), 1.0f);                                          // aro branco
    if (r > size - 0.9f) return p;
    static const std::pair<float, float> groove[] = { { 0.0f, 0.70f }, { 1.2f, 0.73f }, { 2.3f, 0.61f }, { 3.2f, 0.545f }, { 4.6f, 0.575f }, { 6.0f, 0.665f }, { 8.0f, 0.70f } };
    const float d = (size - 0.9f - r) / scale;
    size_t i = 0;
    while (i + 2 < std::size (groove) && groove[i + 1].first <= d) ++i;
    const float u = juce::jlimit (0.0f, 1.0f, (d - groove[i].first) / (groove[i + 1].first - groove[i].first));
    p.over (groove[i].second + u * (groove[i + 1].second - groove[i].second) - 0.045f * c, 1.0f);
    return p;
}

// ---- sombra dentro do sulco, cone e topo; vai por cima do arco
Paint ringCap (float x, float y, float size)
{
    Paint p;
    const float outer = size * 0.655f, top = size * (size > 21.0f ? 0.425f : 0.385f), r = std::sqrt (x * x + y * y);
    if (r < size - 0.9f) p.over (0x04080bu, 0.94f * castShadow (x, y, outer, size + 9.0f * ringScale (size)));
    p.over (0x10181cu, 0.30f * (1.0f - smooth (outer, outer + 1.6f, r)));                // contato do cone com o sulco
    cone (p, x, y, outer, top);
    return p;
}

// ---- botoes chatos do circulo dos filtros. size = raio da face
Paint flatFace (float x, float y, float size)
{
    Paint p;
    const float r = std::sqrt (x * x + y * y), c = facing (x, y, r);
    p.over (0x0b1c24u, 0.45f * (1.0f - smooth (size + 0.4f, size + 1.6f, std::sqrt ((x - 0.7f) * (x - 0.7f) + (y - 0.9f) * (y - 0.9f)))));
    if (r < size + 0.55f) p.over (0.83f + 0.17f * c, 1.0f);
    if (r < size - 0.35f) p.over (0.690f - 0.0022f * (x + 1.6f * y), 1.0f);
    return p;
}

// ---- botao dos mostradores de onda. size = raio
Paint dialShadow (float x, float y, float size)
{
    Paint p;
    p.over (0x000305u, (darkSkin() ? 0.55f : 0.95f) * castShadow (x, y, size * 0.93f, size * 2.1f));
    return p;
}

Paint dialCap (float x, float y, float size)
{
    Paint p;
    const float r = std::sqrt (x * x + y * y), c = facing (x, y, r);
    if (r > size + 0.2f) return p;
    p.over (juce::jlimit (0.16f, 1.0f, 0.66f + 0.36f * c), 1.0f);                         // aba clara
    if (r < size - 1.1f) p.over (juce::jlimit (0.14f, 0.92f, 0.60f + 0.27f * c), 1.0f);
    cone (p, x, y, size - 2.5f, size * 0.545f);
    return p;
}

// ---- esfera dos trilhos. size = raio
Paint sphereShade (float x, float y, float size)
{
    Paint p;
    const float sx = x - 0.16f * size, sy = y - 0.22f * size, r = std::sqrt (x * x + y * y);
    p.over (0x05090bu, 0.50f * (1.0f - smooth (size * 0.86f, size * 1.30f, std::sqrt (sx * sx + sy * sy))));       // sombra na chapa
    if (r > size) return p;
    const float nx = x / size, ny = y / size, nz = std::sqrt (std::max (0.0f, 1.0f - nx * nx - ny * ny));
    const float light = std::max (0.0f, -0.52f * nx - 0.58f * ny + 0.63f * nz);
    const float gloss = std::pow (std::max (0.0f, light), 14.0f);
    float v = 0.20f + 0.58f * light + 0.42f * gloss;
    v *= 1.0f - 0.55f * smooth (0.72f, 1.0f, r / size) * smooth (0.1f, 0.9f, 0.62f * nx + 0.78f * ny);             // beirada na sombra
    p.over (v, 1.0f);
    return p;
}

// ---- luzes de selecao. size = raio da luz
Paint light (float x, float y, float size, bool on)
{
    Paint p;
    const float r = std::sqrt (x * x + y * y), c = facing (x, y, r);
    if (r < size + 1.5f)
    {
        p.over (nightSkin() ? 0x04080bu : 0x3f6c7cu, juce::jlimit (0.0f, 1.0f, 0.25f + 1.2f * c));
        p.over (nightSkin() ? 0x62879au : 0xffffffu, juce::jlimit (0.0f, 1.0f, 0.15f - 1.25f * c));
    }
    if (r > size) return p;
    const float nx = x / size, ny = y / size, nz = std::sqrt (std::max (0.0f, 1.0f - nx * nx - ny * ny));
    const float l = std::max (0.0f, -0.50f * nx - 0.56f * ny + 0.66f * nz), gloss = std::pow (l, 16.0f);
    if (! on) { p.over (0.26f + 0.50f * l + 0.36f * gloss, 1.0f); return p; }
    const Colour base = darkSkin() ? Colour (0xff5fbd1c) : Colour (0xfff08a12), shade = darkSkin() ? Colour (0xff14430a) : Colour (0xff5c2902);
    p.over (shade.interpolatedWith (base, std::min (1.0f, 1.12f * l)).interpolatedWith (juce::Colours::white, 0.80f * gloss).getARGB(), 1.0f);
    return p;
}
Paint lightOn (float x, float y, float size)  { return light (x, y, size, true); }
Paint lightOff (float x, float y, float size) { return light (x, y, size, false); }

// ---- disco do simbolo. size = raio
Paint discShade (float x, float y, float size)
{
    Paint p;
    const float r = std::sqrt (x * x + y * y) / size;
    if (r > 1.0f) return p;
    const float a = std::atan2 (y, x);
    // dois reflexos opostos, estreitos, como a luz em um DVD
    auto beam = [a] (float centre, float width) { const float d = std::fabs (std::remainder (a - centre, juce::MathConstants<float>::pi)); return std::exp (-d * d / (width * width)); };
    const float sheen = 0.50f + 0.46f * beam (-0.75f, 0.30f) - 0.13f * beam (0.82f, 0.42f);
    Colour base = Colour (0xff49606d).interpolatedWith (juce::Colours::white, juce::jlimit (0.0f, 1.0f, sheen));
    base = base.interpolatedWith (Colour (0xff62c8dc), 0.42f * beam (-0.36f, 0.16f)).interpolatedWith (Colour (0xff8fdc46), 0.34f * beam (-1.14f, 0.15f));
    p.over (base.getARGB(), 1.0f);
    if (r > 0.955f) p.over (0x1b2b34u, 0.75f);                          // borda
    if (r < 0.40f) p.over (0x1b2b34u, 0.80f);                           // fim da area gravada
    if (r < 0.365f) { p = {}; p.over (0xd8e2e7u, 0.92f); }                // anel transparente
    if (r < 0.215f) { p = {}; p.over (0x16242du, 1.0f); }
    if (r < 0.165f) p.over (0x04090cu, 1.0f);                           // furo
    return p;
}

// Cada peca e calculada uma vez por tamanho e por skin, e depois so copiada para a tela. O centro pode ficar na borda ou
// no meio de um pixel: as duas versoes sao calculadas separadamente, sem suavizar nada depois.
class Sprites
{
public:
    const juce::Image& get (Part part, float size, float margin, float k, bool halfX, bool halfY, Shade shade)
    {
        const auto key = std::make_tuple ((int) part * 16 + (halfX ? 1 : 0) + (halfY ? 2 : 0) + 4 * (int) current, juce::roundToInt (size * 1000.0f), juce::roundToInt (k * 10000.0f));
        if (const auto found = images.find (key); found != images.end()) return found->second;
        if (images.size() > 200) images.clear();

        const int half = reach (size, margin, k), n = 2 * half + 1, sub = k > 2.6f ? 3 : 5;
        const float ox = 0.5f - (float) half - (halfX ? 0.5f : 0.0f), oy = 0.5f - (float) half - (halfY ? 0.5f : 0.0f);
        juce::Image im (juce::Image::ARGB, n, n, true, juce::SoftwareImageType());
        {
            juce::Image::BitmapData d (im, juce::Image::BitmapData::writeOnly);
            for (int y = 0; y < n; ++y)
                for (int x = 0; x < n; ++x)
                {
                    Paint sum;
                    for (int j = 0; j < sub; ++j)
                        for (int i = 0; i < sub; ++i)
                        {
                            const auto s = shade (((float) x + ox + ((float) i + 0.5f) / (float) sub - 0.5f) / k, ((float) y + oy + ((float) j + 0.5f) / (float) sub - 0.5f) / k, size);
                            sum.r += s.r; sum.g += s.g; sum.b += s.b; sum.a += s.a;
                        }
                    const float m = 255.0f / (float) (sub * sub);
                    auto byte = [m] (float v) { return (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (v * m)); };
                    reinterpret_cast<juce::PixelARGB*> (d.getPixelPointer (x, y))->setARGB (byte (sum.a), byte (sum.r), byte (sum.g), byte (sum.b));
                }
        }
        return images.emplace (key, juce::NativeImageType().convert (im)).first->second;
    }

    static int reach (float size, float margin, float k) { return (int) std::ceil ((size + margin) * k) + 1; }

private:
    std::map<std::tuple<int, int, int>, juce::Image> images;
};

void sprite (Graphics& g, Part part, Point c, float size, float margin, Shade shade)
{
    const juce::SharedResourcePointer<Sprites> sprites;
    const float k = Pixels (g).k;
    const float x = std::round (c.x * k * 2.0f) * 0.5f, y = std::round (c.y * k * 2.0f) * 0.5f;
    const auto& im = sprites->get (part, size, margin, k, x != std::floor (x), y != std::floor (y), shade);
    const auto half = (float) Sprites::reach (size, margin, k);
    g.setOpacity (1.0f);
    g.drawImageTransformed (im, AffineTransform::translation (std::floor (x) - half, std::floor (y) - half).scaled (1.0f / k));
}
}

struct DrawingCache::Shared { juce::SharedResourcePointer<Faces> faces; juce::SharedResourcePointer<Sprites> sprites; };
DrawingCache::DrawingCache() : shared (std::make_unique<Shared>()) {}
DrawingCache::~DrawingCache() = default;

void sphere (Graphics& g, Point c, float r) { sprite (g, Part::Sphere, c, r, 0.4f * r, sphereShade); }

void sliderThumb (Graphics& g, Point c, float r, bool split)
{
    if (modernSkin()) { if (std::fabs (r - 6.0f) < 0.1f) modern::fader (g, c, split); else modern::handle (g, c, r); return; }        // 6: os trilhos verticais
    sphere (g, c, r);
    if (! split) return;
    const Pixels px (g);                                    // o risco que separa as duas metades do Attack: valor em cima, luz embaixo
    const float one = px.line (1.0f), w = r - 0.4f, y = px (c.y);
    g.setColour (look().value);
    g.fillRect (px (Rect (c.x - w, y - one, 2 * w, one)));
    g.setColour (Colour (0xffe8ebf4));
    g.fillRect (px (Rect (c.x - w + 0.3f, y, 2 * w - 0.6f, one)));
}

void radio (Graphics& g, Point c, bool on)
{
    if (modernSkin()) { modern::lamp (g, c, on); return; }
    sprite (g, on ? Part::LightOn : Part::LightOff, Pixels (g) (c), 3.9f, 1.8f, on ? lightOn : lightOff);
}

void discLogo (Graphics& g, Point c, float r) { sprite (g, Part::Disc, c, r, 0.0f, discShade); }

void lcd (Graphics& g, Rect area)
{
    if (modernSkin()) { modern::lcd (g, area); return; }
    const Pixels px (g);
    const auto r = px (area);
    const float one = px.line (1.0f);
    g.setColour (metal (0xfff4f8f9).withAlpha (0.75f));                        // luz embaixo e a direita
    g.fillRoundedRectangle (r.expanded (one).translated (0.35f * one, 0.35f * one), 2.6f);
    g.setColour (metal (0xff36525e));
    g.fillRoundedRectangle (r.expanded (one).withTrimmedBottom (one).withTrimmedRight (one), 2.6f);
    g.setColour (col::lcdBack());
    g.fillRoundedRectangle (r, 2.0f);
    g.setColour (juce::Colours::black);
    g.fillRect (r.withHeight (one).reduced (1.5f, 0.0f));
}

void menuArrow (Graphics& g, Rect area)
{
    if (modernSkin()) { modern::menuArrow (g, area); return; }
    const Pixels px (g);
    const auto r = px (area);
    const float one = px.line (1.0f);
    g.setColour (metal (0xff48646f));
    g.fillRoundedRectangle (r, 1.8f);
    g.setGradientFill (ColourGradient (metal (0xff9db4bb), r.getX(), r.getY(), metal (0xff718f99), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r.reduced (one), 1.0f);
    const auto c = r.getCentre();
    Path t;
    t.addTriangle (c.x - 2.8f, c.y - 1.5f, c.x + 2.8f, c.y - 1.5f, c.x, c.y + 2.1f);
    g.setColour (nightSkin() ? Colour (0xffb9cbd3) : Colour (0xfff2f7f8));
    g.fillPath (t);
}

// ==================================================================== botoes giratorios
void ringTick (Graphics& g, Point c, float degrees, float from, float to)
{
    if (modernSkin()) { modern::tick (g, c, degrees, from, to); return; }
    const Pixels px (g);
    const auto m = px (c);
    const auto a = polar (m, from, degrees), b = polar (m, to, degrees);
    const float one = px.line (1.0f);
    const bool flat = std::fabs (std::remainder (degrees, 180.0f)) > 89.0f;
    const Point side (flat ? 0.0f : 0.5f * one, flat ? 0.5f * one : 0.0f);
    g.setColour (metal (0xfff4f8f9).withAlpha (0.85f));
    g.drawLine ({ a + side, b + side }, one);
    g.setColour (ink (0xff31525f));
    g.drawLine ({ a - side, b - side }, one);
}

void ringKnobBody (Graphics& g, const RingKnob& k)
{
    if (modernSkin()) { modern::knobBody (g, k); return; }
    sprite (g, Part::RingBody, Pixels (g) (k.centre), k.radius, 7.5f, ringBody);
}

void ringKnobValue (Graphics& g, const RingKnob& k, float degrees)
{
    if (modernSkin()) { modern::knobValue (g, k, degrees); return; }
    const Pixels px (g);
    const auto c = px (k.centre);
    const float r = k.radius;
    if (std::fabs (degrees - k.arcFrom) > 0.4f)
    {
        const bool small = r < 14.0f;
        arc (g, c, r - (small ? 2.15f : 4.5f), std::min (k.arcFrom, degrees), std::max (k.arcFrom, degrees), px.line (small ? 1.7f : 2.4f), look().value);
    }
    if (k.closed > 0.0f) shutters (g, c, r - 0.9f, 0.70f * r, k.closed);

    sprite (g, Part::RingCap, c, r, 1.0f, ringCap);

    // ponteiro: um risco escuro ao lado de um claro
    const float one = px.line (1.0f), along = degrees + 90.0f;
    const auto a = polar (c, r * 0.60f, degrees), b = polar (c, r + 0.4f, degrees), side = polar ({}, 0.5f * one, along);
    g.setColour (Colour (0xff1b1b45));
    g.drawLine ({ a - side, b - side }, one);
    g.setColour (juce::Colours::white);
    g.drawLine ({ a + side, b + side }, one);
}

void flatKnobSocket (Graphics& g, Point centre)
{
    if (modernSkin()) { modern::flatSocket (g, centre); return; }
    const Pixels px (g);
    const auto c = px (centre);
    const float one = px.line (1.0f), r = 22.8f;
    auto ring = [&] (float radius, Colour colour, Point shift) { g.setColour (colour); g.drawEllipse (Rect (2 * radius, 2 * radius).withCentre (c + shift), one); };
    g.setGradientFill (ColourGradient (metal (0xffb4c4c9), c.x, c.y - r, metal (0xff9db1b7), c.x, c.y + r, false));
    g.fillEllipse (Rect (2 * r, 2 * r).withCentre (c));
    ring (r, metal (0xfff0f5f6), { 0.45f * one, 0.45f * one });
    ring (r, metal (0xff6f929e), { -0.45f * one, -0.45f * one });
    const auto lo = polar (c, 18.8f, -146.0f), hi = polar (c, 18.8f, 146.0f);
    g.setColour (ink (0xff48616b));
    g.drawEllipse (Rect (3.6f, 3.6f).withCentre (lo), one);
    g.fillEllipse (Rect (4.2f, 4.2f).withCentre (hi));
}

void flatKnob (Graphics& g, Point centre, float degrees)
{
    if (modernSkin()) { modern::flatKnob (g, centre, degrees); return; }
    const Pixels px (g);
    const auto c = px (centre);
    const float w = px.line (2.4f);
    arc (g, c, 17.4f, std::min (138.0f, degrees), 138.0f, w, look().track);
    arc (g, c, 17.4f, -138.0f, degrees, w, look().value);
    sprite (g, Part::FlatFace, c, 15.4f, 2.2f, flatFace);

    const auto d = polar (c, 10.2f, degrees * 0.985f);                   // cavidade que indica a posicao
    g.setColour (Colour (0xffe9edf1));
    g.fillEllipse (Rect (6.4f, 6.4f).withCentre (d.translated (0.45f, 0.55f)));
    g.setGradientFill (ColourGradient (Colour (0xff59646e), d.x - 1.8f, d.y - 2.0f, Colour (0xffc8cfd6), d.x + 1.9f, d.y + 2.2f, false));
    g.fillEllipse (Rect (5.8f, 5.8f).withCentre (d));
}

void bandMark (Graphics& g, Point c, es3::ResonanceBand band, Colour ink, Colour shade)
{
    if (band == es3::ResonanceBand::Auto) return;
    constexpr float reach = 6.6f, low = 2.8f, high = -3.4f;
    Path p;
    p.startNewSubPath (c.x - reach, c.y + low);
    if (band == es3::ResonanceBand::Shelf)
    {
        p.lineTo (c.x - 3.4f, c.y + low);
        p.cubicTo (c.x - 0.4f, c.y + low, c.x - 0.8f, c.y + high, c.x + 2.2f, c.y + high);
        p.lineTo (c.x + reach, c.y + high);
    }
    else
    {
        const float half = band == es3::ResonanceBand::Wide ? 5.4f : 2.0f;
        p.lineTo (c.x - half, c.y + low);
        p.cubicTo (c.x - 0.45f * half, c.y + low, c.x - 0.45f * half, c.y + high, c.x, c.y + high);
        p.cubicTo (c.x + 0.45f * half, c.y + high, c.x + 0.45f * half, c.y + low, c.x + half, c.y + low);
        p.lineTo (c.x + reach, c.y + low);
    }
    const float one = Pixels (g).line (1.0f);
    const juce::PathStrokeType stroke (std::max (1.3f, one), juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (shade);
    g.strokePath (p, stroke, AffineTransform::translation (0.4f * one, 0.8f * one));
    g.setColour (ink);
    g.strokePath (p, stroke);
}

void dialKnob (Graphics& g, Point centre, float degrees)
{
    if (modernSkin()) { modern::dialKnob (g, centre, degrees); return; }
    const Pixels px (g);
    const auto c = px (centre);
    constexpr float r = 17.4f;
    sprite (g, Part::DialShadow, c, r, 1.15f * r, dialShadow);
    sprite (g, Part::DialCap, c, r, 0.6f, dialCap);

    const float one = px.line (1.0f);
    const auto a = polar (c, r * 0.80f, degrees), b = polar (c, r + 0.4f, degrees), side = polar ({}, 0.5f * one, degrees + 90.0f);
    g.setColour (Colour (0xff1b1b45));
    g.drawLine ({ a - side, b - side }, one);
    g.setColour (juce::Colours::white);
    g.drawLine ({ a + side, b + side }, one);
}

void shutters (Graphics& g, Point centre, float radius, float notch, float closed)
{
    const Pixels px (g);
    const auto c = px (centre);
    const float open = radius * (1.0f - juce::jlimit (0.0f, 1.0f, closed)), one = px.line (1.0f);
    if (open >= radius - 0.05f) return;
    Graphics::ScopedSaveState state (g);
    Path dial;
    dial.addEllipse (Rect (2 * radius, 2 * radius).withCentre (c));
    g.reduceClipRegion (dial);
    for (float side : { -1.0f, 1.0f })
    {
        const float x = c.x + side * open, far = c.x + side * (radius + 2.0f), top = c.y - radius - 1.0f, bottom = c.y + radius + 1.0f;
        Path edge;                                                          // reta, meia volta em torno do botao, reta
        edge.startNewSubPath (x, top);
        edge.lineTo (x, c.y - notch);
        edge.addCentredArc (x, c.y, notch, notch, 0.0f, 0.0f, side * juce::MathConstants<float>::pi, false);
        edge.lineTo (x, bottom);
        Path panel (edge);
        panel.lineTo (far, bottom); panel.lineTo (far, top); panel.closeSubPath();
        g.setGradientFill (ColourGradient (look().shutter.brighter (0.05f), 0, c.y - radius, look().shutter.darker (0.10f), 0, c.y + radius, false));
        g.fillPath (panel);
        g.setColour (look().shutterEdge);
        g.strokePath (edge, juce::PathStrokeType (one), AffineTransform::translation (side * 0.5f * one, 0.0f));
    }
}

// ==================================================================== botoes retos e chapas
void bevelButton (Graphics& g, Rect area, const String& caption, bool lit, bool enabled)
{
    if (modernSkin())
    {
        modern::key (g, area, 3.0f, lit, enabled);
        text (g, caption, area.getCentre(), 6.0f, (lit ? juce::Colours::white : modern::kInk).withMultipliedAlpha (enabled ? 1.0f : 0.38f), Face::UiBold, Align::Centre, 0.0f, area.getWidth() - 6.0f);
        return;
    }
    const Pixels px (g);
    const auto r = px (area);
    const float one = px.line (1.0f), corner = 2.8f;
    g.setColour (metal (0xffc3cdd1));
    g.fillRoundedRectangle (r.translated (0.0f, one), corner);
    g.setColour (metal (0xff2b3b44));
    g.fillRoundedRectangle (r, corner);
    const auto in = r.reduced (one);
    if (lit) g.setGradientFill (ColourGradient (Colour (darkSkin() ? 0xff9be04au : 0xffe5a864u), 0, in.getY(), Colour (darkSkin() ? 0xff5da81cu : 0xffbd7231u), 0, in.getBottom(), false));
    else
    {
        ColourGradient face (metal (0xffb7c1c7), 0, in.getY(), metal (0xffa3afb6), 0, in.getBottom(), false);
        face.addColour (0.48, metal (0xff96a3ab));
        face.addColour (0.52, metal (0xff85939c));
        g.setGradientFill (face);
    }
    g.fillRoundedRectangle (in, corner - one * 0.6f);
    g.setColour (juce::Colours::white.withAlpha (darkSkin() ? 0.16f : 0.42f));
    g.fillRect (in.withHeight (one).reduced (1.6f, 0.0f));
    const auto colour = lit ? Colour (0xff10181c) : ink (0xff0f171b);
    text (g, caption, r.getCentre(), 6.0f, colour.withMultipliedAlpha (enabled ? 1.0f : 0.38f), Face::UiBold, Align::Centre, 0.0f, r.getWidth() - 6.0f);
}

void popupBox (Graphics& g, Rect r, const String& value, bool lit, bool enabled)
{
    bevelButton (g, r, {}, lit, enabled);
    const auto colour = (! lit ? ink (0xff0f171b) : modernSkin() ? juce::Colours::white : Colour (0xff10181c)).withMultipliedAlpha (enabled ? 1.0f : 0.38f);
    text (g, value, { r.getX() + 7.0f, r.getCentreY() }, 6.0f, colour, Face::UiBold, Align::Left, 0.0f, r.getWidth() - 22.0f);
    for (float side : { -1.0f, 1.0f })
    {
        juce::Path p;
        const float x = r.getRight() - 8.5f, y = r.getCentreY() + 2.9f * side;
        p.addTriangle (x - 2.6f, y - 1.4f * side, x + 2.6f, y - 1.4f * side, x, y + 2.0f * side);
        g.setColour (colour);
        g.fillPath (p);
    }
}

void windowPlate (Graphics& g, Rect area, const String& title)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    g.fillAll (juce::Colours::black.withAlpha (nightSkin() ? 0.55f : 0.42f));
    raisedPlate (g, area, 7.0f);

    // a tarja tem a cor dos mostradores
    const auto r = px (area).reduced (2.0f * one);
    {
        Graphics::ScopedSaveState state (g);
        juce::Path shape;
        shape.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), kTitleStrip, 5.0f, 5.0f, true, true, false, false);
        g.setGradientFill (modernSkin() ? ColourGradient (Colour (0xff12161b), 0, r.getY(), Colour (0xff1a1f25), 0, r.getY() + kTitleStrip, false)
                                        : ColourGradient (Colour (0xff021b27), 0, r.getY(), Colour (0xff043044), 0, r.getY() + kTitleStrip, false));
        g.fillPath (shape);
        g.setColour (modernSkin() ? look().value.withAlpha (0.6f) : Colour (0xff1c7f9a));
        g.fillRect (px (Rect (r.getX(), r.getY() + kTitleStrip - one, r.getWidth(), one)));
    }
    discLogo (g, { r.getX() + 15.0f, r.getY() + 0.5f * kTitleStrip }, 7.5f);
    text (g, title, { r.getX() + 29.0f, r.getY() + 0.5f * kTitleStrip }, 7.8f, look().accent, Face::UiBold, Align::Left, 0.0f, r.getWidth() - 40.0f);
}

void raisedPlate (Graphics& g, Rect area, float corner)
{
    if (modernSkin()) { modern::raised (g, area, corner); return; }
    const Pixels px (g);
    const auto r = px (area);
    const float one = px.line (1.0f);
    for (int i = 6; i > 0; --i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.055f));
        g.fillRoundedRectangle (r.expanded ((float) i * 0.8f).translated (0.0f, 1.6f), corner + (float) i * 0.8f);
    }
    g.setColour (metal (0xff2b3b44));
    g.fillRoundedRectangle (r, corner);
    g.setColour (metal (0xfff4f8f9));
    g.fillRoundedRectangle (r.reduced (one), corner - one);
    ColourGradient plate (metal (0xffd3dde0), 0, r.getY(), metal (0xffa2b6bc), 0, r.getBottom(), false);
    plate.addColour (0.35, metal (0xffc2ced2));
    g.setGradientFill (plate);
    g.fillRoundedRectangle (r.reduced (2.0f * one), corner - 2.0f * one);
}

void card (Graphics& g, Rect r, const String& title)
{
    if (modernSkin()) { modern::card (g, r, title); return; }
    const Pixels px (g);
    const auto area = px (r);
    const float one = px.line (1.0f);
    g.setColour (metal (0xfff6f9fa).withAlpha (0.8f));
    g.fillRoundedRectangle (area.translated (0.0f, one), 6.0f);
    g.setColour (metal (0xff7b969f));
    g.fillRoundedRectangle (area, 6.0f);
    g.setGradientFill (ColourGradient (metal (0xffc9d5d9), 0, area.getY(), metal (0xffb1c1c7), 0, area.getBottom(), false));
    g.fillRoundedRectangle (area.reduced (one), 6.0f - one);
    text (g, title, { r.getX() + 14.0f, r.getY() + 14.0f }, 9.0f, ink (0xff10262f), Face::Heavy, Align::Left);
    g.setColour (metal (0xff7b969f));
    g.fillRect (px (Rect (r.getX() + 14.0f, r.getY() + 23.0f, r.getWidth() - 28.0f, one)));
}

void notePlate (Graphics& g, Rect r)
{
    const float one = Pixels (g).line (1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.22f));
    g.fillRoundedRectangle (r.translated (1.6f, 2.4f), 4.0f);
    g.setColour (modernSkin() ? Colour (0xff4b5764) : Colour (0xff2f93ab));
    g.fillRoundedRectangle (r, 4.0f);
    g.setGradientFill (modernSkin() ? ColourGradient (Colour (0xff1d2228), 0, r.getY(), Colour (0xff101317), 0, r.getBottom(), false)
                                    : ColourGradient (Colour (0xff06303f), 0, r.getY(), Colour (0xff021924), 0, r.getBottom(), false));
    g.fillRoundedRectangle (r.reduced (one), 3.4f);
}

// ==================================================================== icones
void icon (Graphics& g, Icon type, Point c, float w, float h, Colour colour, float thickness)
{
    const Pixels px (g);
    const float stroke = px.line (thickness);
    const bool odd = juce::roundToInt (stroke * px.k) % 2 == 1;                     // traco impar passa pelo centro do pixel
    auto snap = [&] (float v) { return odd ? px.mid (v) : px (v); };
    Path p;
    auto place = [&] (float x, float y) { return Point (snap (c.x + x * 0.5f * w), snap (c.y - y * 0.5f * h)); };
    auto line = [&] (std::initializer_list<Point> points)
    {
        bool first = true;
        for (auto [x, y] : points)
        {
            if (first) p.startNewSubPath (place (x, y)); else p.lineTo (place (x, y));
            first = false;
        }
    };
    auto smoothLine = [&] (std::initializer_list<Point> points)       // curva passando pelos pontos
    {
        Point last; bool first = true;
        for (auto [x, y] : points)
        {
            const auto q = place (x, y);
            if (first) p.startNewSubPath (q);
            else p.cubicTo (0.5f * (last.x + q.x), last.y, 0.5f * (last.x + q.x), q.y, q.x, q.y);
            last = q; first = false;
        }
    };
    switch (type)
    {
        case Icon::Sine:         smoothLine ({ { -1.0f, -0.7f }, { -0.45f, 1.0f }, { 0.35f, -1.0f }, { 1.0f, 1.0f } }); break;
        case Icon::Pulse:        line ({ { -1, -1 }, { -1, 1 }, { -0.35f, 1 }, { -0.35f, -1 }, { 1, -1 }, { 1, 1 } }); break;
        case Icon::Square:       line ({ { -1, -1 }, { -1, 1 }, { 0, 1 }, { 0, -1 }, { 1, -1 }, { 1, 1 } }); break;
        case Icon::ThinPulse:    line ({ { -1, 1 }, { -0.7f, 1 }, { -0.7f, -1 }, { 0.7f, -1 }, { 0.7f, 1 }, { 1, 1 } }); break;
        case Icon::Saw:          line ({ { -1, -1 }, { -1, 1 }, { 1, -1 }, { 1, 1 } }); break;
        case Icon::Triangle:     line ({ { -1, -1 }, { -0.2f, 1 }, { 0.42f, -0.9f }, { 1, 0.9f } }); break;
        case Icon::SawDown:      line ({ { -0.7f, -0.4f }, { -0.7f, 1 }, { 0.8f, -1 } }); break;
        case Icon::SawUp:        line ({ { -0.8f, -1 }, { 0.7f, 1 }, { 0.7f, -0.4f } }); break;
        case Icon::SquareUni:    line ({ { -1.0f, -1 }, { -0.62f, -1 }, { -0.62f, 1 }, { 0.0f, 1 }, { 0.0f, -1 }, { 0.62f, -1 }, { 0.62f, 1 }, { 1.0f, 1 } }); break;
        case Icon::SquareBi:     line ({ { -1.0f, -1 }, { -0.62f, -1 }, { -0.62f, 1 }, { 0.0f, 1 }, { 0.0f, -1 }, { 0.62f, -1 }, { 0.62f, 1 }, { 1.0f, 1 } }); break;
        case Icon::RandomStep:   line ({ { -1.1f, 0.4f }, { -0.7f, 0.4f }, { -0.7f, -0.3f }, { -0.3f, -0.3f }, { -0.3f, -1 }, { 0.1f, -1 }, { 0.1f, 0.2f }, { 0.4f, 0.2f }, { 0.4f, 1 }, { 0.8f, 1 }, { 0.8f, -0.2f }, { 1.1f, -0.2f } }); break;
        case Icon::RandomSmooth: smoothLine ({ { -1.1f, 0.0f }, { -0.7f, 0.6f }, { -0.3f, -1.0f }, { 0.1f, 1.0f }, { 0.45f, -0.7f }, { 0.75f, 0.4f }, { 1.1f, -0.3f } }); break;
    }
    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (stroke, juce::PathStrokeType::mitered, juce::PathStrokeType::square));
}

void chain (Graphics& g, Point c, float degrees, Colour colour)
{
    const float one = Pixels (g).line (1.0f);
    Graphics::ScopedSaveState state (g);
    g.addTransform (AffineTransform::rotation (juce::degreesToRadians (degrees)).translated (c.x, c.y));
    for (float side : { -1.0f, 1.0f })
    {
        Path link;
        link.addRoundedRectangle (side * 3.0f - 3.2f, -2.1f, 6.4f, 4.2f, 2.1f);
        link.applyTransform (AffineTransform::rotation (side * 0.5f, side * 3.1f, 0.0f));
        g.setColour (metal (0xfff4f8f9).withAlpha (0.45f));
        g.strokePath (link, juce::PathStrokeType (one), AffineTransform::translation (0.5f * one, 0.7f * one));
        g.setColour (colour);
        g.strokePath (link, juce::PathStrokeType (one));
    }
}

} // namespace ui
