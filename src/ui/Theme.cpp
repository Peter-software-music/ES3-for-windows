#include "Theme.h"

#include "ES3Assets.h"

namespace ui
{

using juce::ColourGradient;
using juce::Path;
using juce::AffineTransform;

// ==================================================================== texto
namespace
{
struct FaceData
{
    juce::Typeface::Ptr typeface;
    float heightPerCap = 2.0f;

    void load (const char* data, int size)
    {
        typeface = juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (juce::Font (juce::FontOptions (typeface).withHeight (100.0f)), "H", 0.0f, 0.0f);
        Path p;
        glyphs.createPath (p);
        if (p.getBounds().getHeight() > 1.0f) heightPerCap = 100.0f / p.getBounds().getHeight();
    }
};

struct Faces
{
    std::array<FaceData, 4> face;
    Faces()
    {
        face[0].load (ES3Assets::SairaCondensedMedium_ttf, ES3Assets::SairaCondensedMedium_ttfSize);
        face[1].load (ES3Assets::ShareTechRegular_ttf, ES3Assets::ShareTechRegular_ttfSize);
        face[2].load (ES3Assets::Vera_ttf, ES3Assets::Vera_ttfSize);
        face[3].load (ES3Assets::VeraBd_ttf, ES3Assets::VeraBd_ttfSize);
    }
};

const FaceData& faceData (Face f)
{
    static juce::SharedResourcePointer<Faces> faces;
    return faces->face[(size_t) f];
}
}

juce::Font font (Face f, float cap)
{
    const auto& d = faceData (f);
    return juce::Font (juce::FontOptions (d.typeface).withHeight (cap * d.heightPerCap));
}

float textWidth (const String& s, float cap, Face f) { return juce::GlyphArrangement::getStringWidth (font (f, cap), s); }

void text (Graphics& g, const String& s, Point c, float cap, Colour colour, Face f, Align align, float degrees)
{
    const auto ft = font (f, cap);
    const float w = juce::GlyphArrangement::getStringWidth (ft, s);
    const float x = align == Align::Left ? 0.0f : (align == Align::Centre ? -0.5f * w : -w);
    juce::GlyphArrangement glyphs;
    glyphs.addLineOfText (ft, s, x, 0.5f * cap);
    g.setColour (colour);
    glyphs.draw (g, AffineTransform::rotation (juce::degreesToRadians (degrees)).translated (c.x, c.y));
}

// ==================================================================== formas basicas
Point polar (Point c, float r, float degrees)
{
    const float a = juce::degreesToRadians (degrees);
    return { c.x + r * std::sin (a), c.y - r * std::cos (a) };
}

void arc (Graphics& g, Point c, float r, float from, float to, float thickness, Colour colour, bool rounded)
{
    if (std::fabs (to - from) < 0.2f) return;
    Path p;
    p.addCentredArc (c.x, c.y, r, r, 0.0f, juce::degreesToRadians (from), juce::degreesToRadians (to), true);
    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, rounded ? juce::PathStrokeType::rounded : juce::PathStrokeType::butt));
}

namespace
{
void disc (Graphics& g, Point c, float r) { g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r); }
void circle (Graphics& g, Point c, float r, float thickness) { g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, thickness); }

void softShadow (Graphics& g, Point c, float r, float spread, float alpha)
{
    ColourGradient grad (juce::Colours::black.withAlpha (alpha), c.x, c.y, juce::Colours::transparentBlack, c.x + r + spread, c.y, true);
    grad.addColour (r / (r + spread) * 0.92, juce::Colours::black.withAlpha (alpha * 0.8f));
    g.setGradientFill (grad);
    disc (g, c, r + spread);
}
}

juce::Path superEllipse (Point c, float rx, float ry, float power)
{
    Path p;
    constexpr int steps = 120;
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

// ==================================================================== pecas
void ball (Graphics& g, Point c, float r, float brightness)
{
    auto grey = [brightness] (juce::uint32 argb) { return Colour (argb).withMultipliedBrightness (brightness); };
    ColourGradient grad (grey (0xffe9eef2), c.x - 0.36f * r, c.y - 0.44f * r, grey (0xff39464e), c.x + 0.82f * r, c.y + 0.92f * r, true);
    grad.addColour (0.22, grey (0xffbfc6cd));
    grad.addColour (0.52, grey (0xff8f97a1));
    grad.addColour (0.80, grey (0xff66727c));
    g.setGradientFill (grad);
    disc (g, c, r);
}

void sliderThumb (Graphics& g, Point c, float r, bool split)
{
    softShadow (g, c.translated (0.7f, 1.2f), r, 2.0f, 0.38f);
    ball (g, c, r);
    if (split)
    {
        g.setColour (col::orange);
        g.fillRect (Rect (c.x - r + 0.6f, c.y - 0.9f, 2 * r - 1.2f, 1.8f));
    }
}

void lcd (Graphics& g, Rect r)
{
    g.setColour (juce::Colours::white.withAlpha (0.45f));
    g.fillRoundedRectangle (r.expanded (0.6f).translated (0.0f, 0.5f), 2.6f);
    g.setColour (Colour (0xff3d5560));
    g.fillRoundedRectangle (r.expanded (0.6f).translated (0.0f, -0.2f), 2.6f);
    g.setColour (col::lcdBack);
    g.fillRoundedRectangle (r, 2.2f);
}

void menuArrow (Graphics& g, Rect r)
{
    g.setGradientFill (ColourGradient (Colour (0xff8fa9b1), r.getX(), r.getY(), Colour (0xff6d8b95), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 1.8f);
    g.setColour (Colour (0xff48646f));
    g.drawRoundedRectangle (r, 1.8f, 0.7f);
    Path t;
    const auto c = r.getCentre();
    t.addTriangle (c.x - 2.7f, c.y - 1.4f, c.x + 2.7f, c.y - 1.4f, c.x, c.y + 1.9f);
    g.setColour (Colour (0xffe3edf0));
    g.fillPath (t);
}

void radio (Graphics& g, Point c, bool on)
{
    constexpr float r = 3.5f;
    g.setColour (Colour (0xff567079));
    disc (g, c.translated (-0.45f, -0.5f), r + 1.1f);
    g.setColour (Colour (0xffeef3f5));
    disc (g, c.translated (0.35f, 0.45f), r + 1.1f);
    ColourGradient grad (on ? Colour (0xfff0b27c) : Colour (0xffe2e7ec), c.x - 1.4f, c.y - 1.7f,
                         on ? Colour (0xff5a2a06) : Colour (0xff4d585f), c.x + 3.0f, c.y + 3.4f, true);
    grad.addColour (0.45, on ? Colour (0xffbd6d2c) : Colour (0xff98a3ab));
    g.setGradientFill (grad);
    disc (g, c, r);
}

// ==================================================================== botoes giratorios
namespace
{
// Corpo conico com topo chato, iluminado de cima e da esquerda, como nos botoes do painel original.
void coneKnob (Graphics& g, Point c, float outer, float top)
{
    const float d = outer * 0.707f;
    ColourGradient cone (Colour (0xfffdfdfc), c.x - d, c.y - d, Colour (0xff24363f), c.x + d, c.y + d, false);
    cone.addColour (0.13, Colour (0xffe3e6e8));
    cone.addColour (0.36, Colour (0xffbfc4c9));
    cone.addColour (0.58, Colour (0xff8d969e));
    cone.addColour (0.80, Colour (0xff4f5e67));
    g.setGradientFill (cone);
    disc (g, c, outer);
    g.setColour (Colour (0x30ffffff));
    disc (g, c, top + 0.6f);
    g.setGradientFill (ColourGradient (Colour (0xffaab0b4), c.x - 0.6f * top, c.y - 0.7f * top, Colour (0xff949ba1), c.x + 0.7f * top, c.y + 0.8f * top, false));
    disc (g, c, top);
}
}

void ringKnobBody (Graphics& g, const RingKnob& k)
{
    const auto c = k.centre;
    const float r = k.radius;
    g.setColour (Colour (0x70536a75));                                   // aro: sombra em cima, linha clara, sulco
    disc (g, c.translated (-0.45f, -0.5f), r + 0.8f);
    g.setColour (Colour (0xffdce6ea));
    disc (g, c.translated (0.25f, 0.35f), r + 0.5f);
    g.setGradientFill (ColourGradient (Colour (0xff626e76), c.x - 0.62f * r, c.y - 0.62f * r, Colour (0xff98a5ac), c.x + 0.62f * r, c.y + 0.62f * r, false));
    disc (g, c, r - 0.8f);
    ColourGradient inner (Colour (0xffadb3b7), c.x, c.y, Colour (0x00adb3b7), c.x + r - 1.6f, c.y, true);
    inner.addColour ((r - 5.4f) / (r - 1.6f), Colour (0xffadb3b7));
    g.setGradientFill (inner);
    disc (g, c, r - 1.6f);
}

void ringKnobValue (Graphics& g, const RingKnob& k, float degrees)
{
    const auto c = k.centre;
    const float r = k.radius, cone = r - 6.5f, top = r - 12.6f;
    if (k.showArc && std::fabs (degrees - k.arcFrom) > 0.4f)
    {
        const float a = std::min (k.arcFrom, degrees), b = std::max (k.arcFrom, degrees);
        arc (g, c, r - 3.8f, a, b, 4.9f, Colour (0xffd39560));
        arc (g, c, r - 5.4f, a, b, 1.6f, Colour (0x66f3cfa9));
    }

    // sombra do cone, caindo para baixo e para a direita
    {
        Graphics::ScopedSaveState state (g);
        Path clip;
        clip.addEllipse (c.x - r + 1.2f, c.y - r + 1.2f, 2 * r - 2.4f, 2 * r - 2.4f);
        g.reduceClipRegion (clip);
        const Point s = c.translated (2.5f, 2.9f);
        ColourGradient shade (Colour (0xf0081419), s.x, s.y, Colour (0x00081419), s.x + cone + 2.6f, s.y, true);
        shade.addColour ((cone - 1.6f) / (cone + 2.6f), Colour (0xf0081419));
        shade.addColour ((cone + 0.4f) / (cone + 2.6f), Colour (0x90122127));
        g.setGradientFill (shade);
        disc (g, s, cone + 2.6f);
    }

    // ponteiro
    const auto a = polar (c, cone - 1.5f, degrees), b = polar (c, r + 0.2f, degrees);
    g.setColour (Colour (0xff14252d));
    g.drawLine ({ a.translated (0.5f, 0.6f), b.translated (0.5f, 0.6f) }, 1.3f);
    g.setColour (juce::Colours::white);
    g.drawLine ({ a, b }, 1.0f);

    coneKnob (g, c, cone, top);
}

void flatKnob (Graphics& g, Point c, float degrees)
{
    constexpr float face = 15.4f;
    arc (g, c, 17.4f, -138.0f, 138.0f, 2.9f, Colour (0xff1f4d5a));
    arc (g, c, 17.4f, -138.0f, degrees, 2.9f, col::orange);
    g.setColour (Colour (0xff6f8790));
    disc (g, c.translated (0.4f, 0.6f), face + 0.5f);
    g.setGradientFill (ColourGradient (Colour (0xffadb2bb), c.x - 8, c.y - 12, Colour (0xff999fa8), c.x + 8, c.y + 12, false));
    disc (g, c, face);

    const auto d = polar (c, 10.2f, degrees * 0.985f);        // cavidade que indica a posicao
    g.setColour (Colour (0xffdde3e8));
    disc (g, d.translated (0.5f, 0.6f), 3.3f);
    g.setGradientFill (ColourGradient (Colour (0xff59646e), d.x - 1.6f, d.y - 1.8f, Colour (0xffc4cbd3), d.x + 1.8f, d.y + 2.0f, false));
    disc (g, d, 2.9f);
}

void dialKnob (Graphics& g, Point c, float degrees)
{
    // reflexo azulado no vidro, a direita
    for (float a = 4.0f; a < 96.0f; a += 4.0f)
    {
        const float fade = 1.0f - (a - 4.0f) / 100.0f;
        arc (g, c, 18.3f, a, a + 4.6f, 1.7f, Colour (0xff8fc4d2).withAlpha (0.85f * fade));
        arc (g, c, 20.0f, a, a + 4.6f, 2.6f, Colour (0xff1f6378).withAlpha (0.75f * fade));
    }
    softShadow (g, c.translated (3.6f, 4.4f), 14.0f, 6.0f, 0.9f);

    // aro claro que some do lado da sombra
    for (float a = -168.0f; a < 24.0f; a += 6.0f)
        arc (g, c, 17.2f, a, a + 6.5f, 1.3f, Colour (0xffc9d4da).withAlpha (std::min (1.0f, std::min (a + 178.0f, 34.0f - a) / 45.0f)));

    const auto a = polar (c, 14.0f, degrees), b = polar (c, 23.0f, degrees);
    g.setColour (Colour (0xff0a1418));
    g.drawLine ({ a.translated (0.7f, 0.5f), b.translated (0.7f, 0.5f) }, 1.2f);
    g.setColour (Colour (0xffeef6ea));
    g.drawLine ({ a, b }, 1.2f);
    coneKnob (g, c, 15.9f, 9.3f);
}

// ==================================================================== icones
void icon (Graphics& g, Icon type, Point c, float w, float h, Colour colour, float thickness)
{
    Path p;
    auto line = [&] (std::initializer_list<std::pair<float, float>> points)
    {
        bool first = true;
        for (auto [x, y] : points)
        {
            const float px = c.x + x * 0.5f * w, py = c.y - y * 0.5f * h;
            if (first) p.startNewSubPath (px, py); else p.lineTo (px, py);
            first = false;
        }
    };
    auto smooth = [&] (std::initializer_list<std::pair<float, float>> points)       // curva passando pelos pontos
    {
        float lastX = 0, lastY = 0; bool first = true;
        for (auto [x, y] : points)
        {
            const float px = c.x + x * 0.5f * w, py = c.y - y * 0.5f * h;
            if (first) p.startNewSubPath (px, py);
            else p.cubicTo (0.5f * (lastX + px), lastY, 0.5f * (lastX + px), py, px, py);
            lastX = px; lastY = py; first = false;
        }
    };
    switch (type)
    {
        case Icon::Sine:         smooth ({ { -1.0f, -0.7f }, { -0.45f, 1.0f }, { 0.35f, -1.0f }, { 1.0f, 1.0f } }); break;
        case Icon::Pulse:        line ({ { -1, -1 }, { -1, 1 }, { -0.35f, 1 }, { -0.35f, -1 }, { 1, -1 }, { 1, 1 } }); break;
        case Icon::Square:       line ({ { -1, -1 }, { -1, 1 }, { 0, 1 }, { 0, -1 }, { 1, -1 }, { 1, 1 } }); break;
        case Icon::ThinPulse:    line ({ { -1, 1 }, { -0.75f, 1 }, { -0.75f, -1 }, { 0.75f, -1 }, { 0.75f, 1 }, { 1, 1 } }); break;
        case Icon::Saw:          line ({ { -1, -1 }, { -1, 1 }, { 1, -1 }, { 1, 1 } }); break;
        case Icon::Triangle:     line ({ { -1, -1 }, { -0.2f, 1 }, { 0.42f, -0.9f }, { 1, 0.9f } }); break;
        case Icon::SawDown:      line ({ { -0.7f, -0.4f }, { -0.7f, 1 }, { 0.8f, -1 } }); break;
        case Icon::SawUp:        line ({ { -0.8f, -1 }, { 0.7f, 1 }, { 0.7f, -0.4f } }); break;
        case Icon::SquareUni:    line ({ { -1.2f, -1 }, { -0.6f, -1 }, { -0.6f, 1 }, { 0.05f, 1 }, { 0.05f, -1 }, { 0.65f, -1 }, { 0.65f, 1 }, { 1.0f, 1 }, { 1.0f, -1 }, { 1.2f, -1 } }); break;
        case Icon::SquareBi:     line ({ { -1.2f, 0 }, { -0.6f, 0 }, { -0.6f, 1 }, { 0.0f, 1 }, { 0.0f, -1 }, { 0.6f, -1 }, { 0.6f, 1 }, { 1.0f, 1 }, { 1.0f, 0 }, { 1.2f, 0 } }); break;
        case Icon::RandomStep:   line ({ { -1.1f, 0.4f }, { -0.7f, 0.4f }, { -0.7f, -0.3f }, { -0.3f, -0.3f }, { -0.3f, -1 }, { 0.1f, -1 }, { 0.1f, 0.2f }, { 0.4f, 0.2f }, { 0.4f, 1 }, { 0.8f, 1 }, { 0.8f, -0.2f }, { 1.1f, -0.2f } }); break;
        case Icon::RandomSmooth: smooth ({ { -1.1f, 0.0f }, { -0.7f, 0.6f }, { -0.3f, -1.0f }, { 0.1f, 1.0f }, { 0.45f, -0.7f }, { 0.75f, 0.4f }, { 1.1f, -0.3f } }); break;
    }
    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (thickness, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
}

void chain (Graphics& g, Point c, float degrees, Colour colour)
{
    Graphics::ScopedSaveState state (g);
    g.addTransform (AffineTransform::rotation (juce::degreesToRadians (degrees)).translated (c.x, c.y));
    for (float side : { -1.0f, 1.0f })
    {
        Path link;
        link.addRoundedRectangle (side * 3.0f - 3.2f, -2.1f, 6.4f, 4.2f, 2.1f);
        link.applyTransform (AffineTransform::rotation (side * 0.5f, side * 3.1f, 0.0f));
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.strokePath (link, juce::PathStrokeType (1.2f), AffineTransform::translation (0.4f, 0.6f));
        g.setColour (colour);
        g.strokePath (link, juce::PathStrokeType (1.0f));
    }
}

// ==================================================================== menus
ClassicLook::ClassicLook()
{
    setDefaultSansSerifTypeface (faceData (Face::Vector).typeface);
    const Colour paper (0xfff4f5f6), ink (0xff101a1f), blue (0xff3a6fc4);
    setColour (juce::TooltipWindow::backgroundColourId, Colour (0xfffdf6d8));
    setColour (juce::TooltipWindow::textColourId, ink);
    setColour (juce::TooltipWindow::outlineColourId, Colour (0xff7a8288));
    setColour (juce::PopupMenu::backgroundColourId, paper);
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, blue);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::PopupMenu::headerTextColourId, Colour (0xff4b626d));
    setColour (juce::TextEditor::backgroundColourId, col::lcdBack);
    setColour (juce::TextEditor::textColourId, col::lcdText);
    setColour (juce::TextEditor::highlightColourId, Colour (0xff2c5a4a));
    setColour (juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TextEditor::outlineColourId, Colour (0xff8aa5ad));
    setColour (juce::TextEditor::focusedOutlineColourId, col::orange);
    setColour (juce::CaretComponent::caretColourId, col::orange);
    setColour (juce::AlertWindow::backgroundColourId, Colour (0xffc9d3d7));
    setColour (juce::AlertWindow::textColourId, ink);
    setColour (juce::AlertWindow::outlineColourId, Colour (0xff48646f));
    setColour (juce::TextButton::buttonColourId, Colour (0xff9fb0b8));
    setColour (juce::TextButton::textColourOffId, ink);
    setColour (juce::TextButton::textColourOnId, ink);
}

void ClassicLook::drawCornerResizer (Graphics& g, int w, int h, bool over, bool dragging)
{
    const float size = (float) std::min (w, h);
    for (float k : { 0.35f, 0.6f, 0.85f })
    {
        g.setColour (Colour (0xff24414b).withAlpha (over || dragging ? 0.9f : 0.45f));
        g.drawLine ((float) w - size * k, (float) h - 1.0f, (float) w - 1.0f, (float) h - size * k, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (over || dragging ? 0.6f : 0.25f));
        g.drawLine ((float) w - size * k + 1.2f, (float) h - 1.0f, (float) w - 1.0f, (float) h - size * k + 1.2f, 0.8f);
    }
}

juce::Font ClassicLook::getPopupMenuFont() { return font (Face::Vector, 8.6f); }

void ClassicLook::drawPopupMenuBackground (Graphics& g, int w, int h)
{
    g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
    g.setColour (Colour (0xff8a959b));
    g.drawRect (0, 0, w, h, 1);
}

void ClassicLook::getIdealPopupMenuItemSize (const String& s, bool separator, int standardHeight, int& w, int& h)
{
    if (separator) { w = 40; h = 9; return; }
    w = (int) juce::GlyphArrangement::getStringWidth (getPopupMenuFont(), s) + 44;
    h = standardHeight > 0 ? standardHeight : 19;
}

void ClassicLook::drawPopupMenuItem (Graphics& g, const juce::Rectangle<int>& area, bool separator, bool active, bool highlighted, bool ticked,
                                     bool subMenu, const String& s, const String& shortcut, const juce::Drawable*, const Colour* customColour)
{
    if (separator)
    {
        g.setColour (Colour (0xffc3c9cc));
        g.fillRect (area.getX() + 1, area.getCentreY(), area.getWidth() - 2, 1);
        return;
    }
    auto r = area.toFloat();
    Colour ink = customColour != nullptr ? *customColour : findColour (juce::PopupMenu::textColourId);
    if (highlighted && active)
    {
        g.setGradientFill (ColourGradient (Colour (0xff5b8de0), 0.0f, r.getY(), Colour (0xff2f62b8), 0.0f, r.getBottom(), false));
        g.fillRect (r.reduced (1.0f, 0.0f));
        ink = juce::Colours::white;
    }
    if (! active) ink = ink.withAlpha (0.4f);
    const float cy = r.getCentreY();
    g.setColour (ink);
    if (ticked)
    {
        Path t;
        t.startNewSubPath (r.getX() + 6.0f, cy + 0.3f); t.lineTo (r.getX() + 8.8f, cy + 3.4f); t.lineTo (r.getX() + 13.0f, cy - 4.0f);
        g.strokePath (t, juce::PathStrokeType (1.7f));
    }
    if (subMenu)
    {
        Path t;
        const float x = r.getRight() - 11.0f;
        t.addTriangle (x, cy - 4.0f, x, cy + 4.0f, x + 5.0f, cy);
        g.fillPath (t);
    }
    text (g, s, { r.getX() + 18.0f, cy }, 8.6f, ink, Face::Vector, Align::Left);
    if (shortcut.isNotEmpty()) text (g, shortcut, { r.getRight() - 14.0f, cy }, 7.6f, ink.withMultipliedAlpha (0.7f), Face::Vector, Align::Right);
}

} // namespace ui
