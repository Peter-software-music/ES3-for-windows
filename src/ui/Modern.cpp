#include "Modern.h"

#include "Layout.h"

namespace ui::modern
{

using juce::AffineTransform;
using juce::ColourGradient;
using juce::Path;

const Colour kInk (0xffd5dee6), kSoft (0xff8494a1);

namespace
{
const Colour kGap (0xff0a0c0f), kHigh (0xff2c323a), kLow (0xff1f242a);
constexpr float kTop = 45.0f, kUnder = 274.5f, kDisc = 96.6f, kBite = 100.0f;                  // o vao em volta do circulo dos filtros
Colour black (float alpha) { return juce::Colours::black.withAlpha (alpha); }
Colour white (float alpha) { return juce::Colours::white.withAlpha (alpha); }
Rect ball (Point c, float r) { return Rect (2 * r, 2 * r).withCentre (c); }

Path rounded (Rect r, float corner) { Path p; p.addRoundedRectangle (r, corner); return p; }
Path round (Point c, float r)       { Path p; p.addEllipse (ball (c, r)); return p; }
void fade (Graphics& g, Colour a, float y0, Colour b, float y1) { g.setGradientFill (ColourGradient (a, 0, y0, b, 0, y1, false)); }

// Pintura fosca: um granulado de um pixel, quase invisivel.
void matte (Graphics& g, Rect area, float strength, int seed)
{
    const Pixels px (g);
    const int w = juce::roundToInt (area.getWidth() * px.k), h = juce::roundToInt (area.getHeight() * px.k);
    if (w < 1 || h < 1) return;
    juce::Image im (juce::Image::ARGB, w, h, true, juce::SoftwareImageType());
    {
        juce::Image::BitmapData d (im, juce::Image::BitmapData::writeOnly);
        juce::Random rng (seed);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                const float v = rng.nextFloat() - rng.nextFloat();
                const auto alpha = (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (std::fabs (v) * strength * 255.0f));
                const auto c = v > 0 ? (juce::uint8) 255 : (juce::uint8) 0;
                juce::PixelARGB p (alpha, c, c, c);
                p.premultiply();
                *reinterpret_cast<juce::PixelARGB*> (d.getPixelPointer (x, y)) = p;
            }
    }
    g.setOpacity (1.0f);
    g.drawImageTransformed (im, AffineTransform::translation (std::round (area.getX() * px.k), std::round (area.getY() * px.k)).scaled (1.0f / px.k));
}

// Uma chapa sobre o fundo preto, com recortes. A luz vem de cima: a borda de cima clareia, e a de baixo dos recortes tambem.
void tile (Graphics& g, const Path& shape, std::initializer_list<Path> bites = {})
{
    const float one = Pixels (g).line (1.0f);
    const auto r = shape.getBounds();
    Graphics::ScopedSaveState state (g);
    for (const auto& bite : bites)
    {
        Path outside (bite);
        outside.addRectangle (-50, -50, kWidth + 100, kHeight + 100);
        outside.setUsingNonZeroWinding (false);
        g.reduceClipRegion (outside);
    }
    g.reduceClipRegion (shape);
    fade (g, kHigh, r.getY(), kLow, r.getBottom());
    g.fillPath (shape);
    const juce::PathStrokeType rim (2.0f * one);
    ColourGradient light (white (0.22f), 0, r.getY(), black (0.35f), 0, r.getBottom(), false);
    light.addColour (0.25, white (0.07f));
    g.setGradientFill (light);
    g.strokePath (shape, rim);
    for (const auto& bite : bites)
    {
        const auto b = bite.getBounds();
        fade (g, black (0.30f), b.getY(), white (0.16f), b.getBottom());
        g.strokePath (bite, rim);
    }
}

// Vidro preto rebaixado na chapa
void glass (Graphics& g, const Path& shape, float depth = 1.0f)
{
    const float one = Pixels (g).line (1.0f);
    const auto r = shape.getBounds();
    fade (g, black (0.75f), r.getY(), white (0.20f), r.getBottom());
    g.strokePath (shape, juce::PathStrokeType (2.6f * one));
    fade (g, look().glassTop, r.getY(), look().glassLow, r.getBottom());
    g.fillPath (shape);
    Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (shape);
    for (int i = 4; i > 0; --i) { g.setColour (black (0.13f * depth)); g.strokePath (shape, juce::PathStrokeType (1.5f * (float) i), AffineTransform::translation (0.0f, 0.5f * (float) i)); }
}

// Botao preto de borracha: sombra, aba, topo levemente concavo e o ponteiro branco
void cap (Graphics& g, Point c, float r, float degrees, float pointerFrom = 0.42f)
{
    for (int i = 4; i > 0; --i) { g.setColour (black (0.12f)); g.fillEllipse (ball (c.translated (0.0f, 0.11f * r + 0.4f), r + 0.9f * (float) i * r / 14.0f)); }
    fade (g, Colour (0xff66717d), c.y - r, Colour (0xff0e1114), c.y + r);           g.fillEllipse (ball (c, r));
    const float bevel = 0.055f * r + 0.25f, side = 0.19f * r;
    fade (g, Colour (0xff414953), c.y - r, Colour (0xff1c2126), c.y + r);           g.fillEllipse (ball (c, r - bevel));
    fade (g, Colour (0xff1d2227), c.y - r + side, Colour (0xff3a424b), c.y + r - side); g.fillEllipse (ball (c, r - side + 0.045f * r));
    fade (g, Colour (0xff282d34), c.y - r + side, Colour (0xff30363e), c.y + r - side); g.fillEllipse (ball (c, r - side));
    Path p;
    p.startNewSubPath (polar (c, pointerFrom * r, degrees));
    p.lineTo (polar (c, r - 1.1f, degrees));
    const float w = juce::jlimit (1.2f, 2.1f, 0.14f * r);
    g.setColour (black (0.55f)); g.strokePath (p, juce::PathStrokeType (w + 1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (Colour (0xfff5f9fc)); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// O anel em volta de um botao: o sulco com a parte apagada, e por cima a parte acesa, com um brilho leve
void track (Graphics& g, Point c, float r, float reach, float width)
{
    fade (g, Colour (0xff06080a), c.y - r - 2, Colour (0xff3a444f), c.y + r + 2);   g.fillEllipse (ball (c, r + 0.5f * width + 1.7f));
    g.setColour (Colour (0xff12161a));                                              g.fillEllipse (ball (c, r + 0.5f * width + 0.9f));
    arc (g, c, r, -reach, reach, width, look().track);
}
void lit (Graphics& g, Point c, float r, float from, float to, float width, Colour colour)
{
    if (std::fabs (to - from) < 0.4f) return;
    const float a = std::min (from, to), b = std::max (from, to);
    arc (g, c, r, a, b, width + 3.6f, colour.withMultipliedAlpha (0.14f));
    arc (g, c, r, a, b, width + 1.6f, colour.withMultipliedAlpha (0.24f));
    arc (g, c, r, a, b, width, colour);
}
float ringWidth (float r) { return r < 14.0f ? 1.9f : 2.7f; }
}

// ==================================================================== letras
void name (Graphics& g, const String& s, Point c, Align a, float room, float degrees)
{ text (g, s.toUpperCase().replace ("DB", "dB"), c, 5.6f, kInk, Face::Small, a, degrees, room); }

void scale (Graphics& g, const String& s, Point c, Align a) { text (g, s, c, 5.4f, kSoft, Face::Small, a); }

// ==================================================================== pecas
void knobBody (Graphics& g, const RingKnob& k) { track (g, Pixels (g) (k.centre), k.radius - 0.7f, 135.0f, ringWidth (k.radius)); }

void knobValue (Graphics& g, const RingKnob& k, float degrees)
{
    const auto c = Pixels (g) (k.centre);
    const float shut = juce::jlimit (0.0f, 1.0f, k.closed);                         // oscilador desligado: o anel apaga
    lit (g, c, k.radius - 0.7f, k.arcFrom, degrees, ringWidth (k.radius), look().value.interpolatedWith (look().off, shut).withMultipliedAlpha (1.0f - 0.35f * shut));
    cap (g, c, 0.735f * k.radius, degrees);
}

void flatSocket (Graphics& g, Point centre) { track (g, Pixels (g) (centre), 18.6f, 138.0f, 2.7f); }

void flatKnob (Graphics& g, Point centre, float degrees)
{
    const auto c = Pixels (g) (centre);
    lit (g, c, 18.6f, -138.0f, degrees, 2.7f, look().value);
    cap (g, c, 14.4f, degrees, 0.56f);                                              // o meio fica livre para a banda da ressonancia
}

void dialKnob (Graphics& g, Point centre, float degrees) { cap (g, Pixels (g) (centre), 16.4f, degrees, 0.50f); }

void tick (Graphics& g, Point c, float degrees, float from, float to)
{
    g.setColour (kSoft.withAlpha (0.8f));
    g.drawLine ({ polar (Pixels (g) (c), from, degrees), polar (Pixels (g) (c), to, degrees) }, Pixels (g).line (1.0f));
}

void fader (Graphics& g, Point c, bool split)
{
    const Pixels px (g);
    const float one = px.line (1.0f), y = px (c.y);
    const Rect r = Rect::leftTopRightBottom (px (c.x - 6.5f), y - px (4.5f), px (c.x + 6.5f), y + px (4.5f));
    for (int i = 3; i > 0; --i) { g.setColour (black (0.14f)); g.fillRoundedRectangle (r.expanded (0.7f * (float) i).translated (0.0f, 1.3f), 2.4f + 0.5f * (float) i); }
    g.setColour (Colour (0xff0a0c0f)); g.fillRoundedRectangle (r.expanded (one * 0.5f), 2.4f);
    fade (g, Colour (0xff7a8693), r.getY(), Colour (0xff1c2126), r.getBottom());     g.fillRoundedRectangle (r.reduced (0.5f * one), 2.0f);
    fade (g, Colour (0xff4b5561), r.getY() + one, Colour (0xff2b3138), r.getBottom() - one); g.fillRoundedRectangle (r.reduced (1.5f * one), 1.5f);
    if (split)                                              // as duas metades do Attack: o valor em cima, luz embaixo
    {
        g.setColour (look().value);        g.fillRect (px (Rect (r.getX() + one, y - one, r.getWidth() - 2 * one, one)));
        g.setColour (Colour (0xfff5f9fc)); g.fillRect (px (Rect (r.getX() + one, y, r.getWidth() - 2 * one, one)));
        return;
    }
    const auto line = Rect::leftTopRightBottom (px (c.x - 5.0f), y - one, px (c.x + 5.0f), y + one);
    g.setColour (black (0.5f));        g.fillRect (line.expanded (0.0f, one));
    g.setColour (Colour (0xfff5f9fc)); g.fillRect (line);
}

void handle (Graphics& g, Point centre, float r)
{
    const auto c = Pixels (g) (centre);
    for (int i = 3; i > 0; --i) { g.setColour (black (0.14f)); g.fillEllipse (ball (c.translated (0.0f, 1.0f), r + 0.6f * (float) i)); }
    fade (g, Colour (0xff8593a0), c.y - r, Colour (0xff14181c), c.y + r);            g.fillEllipse (ball (c, r));
    fade (g, Colour (0xff4b5561), c.y - r, Colour (0xff2b3138), c.y + r);            g.fillEllipse (ball (c, 0.80f * r));
    g.setColour (look().value.withAlpha (0.35f)); g.fillEllipse (ball (c, 0.50f * r));
    g.setColour (Colour (0xfff5f9fc));            g.fillEllipse (ball (c, 0.32f * r));
}

void lamp (Graphics& g, Point centre, bool on)
{
    const Pixels px (g);
    const auto c = px (centre);
    const auto colour = look().on;
    if (on)                                                 // o brilho cabe nos 12 x 12 do botao
    {
        ColourGradient halo (colour.withAlpha (0.62f), c.x, c.y, colour.withAlpha (0.0f), c.x + 5.9f, c.y, true);
        halo.addColour (0.70, colour.withAlpha (0.50f));
        g.setGradientFill (halo);
        g.fillEllipse (ball (c, 5.9f));
    }
    fade (g, Colour (0xff050709), c.y - 4.4f, Colour (0xff4b5763), c.y + 4.4f); g.fillEllipse (ball (c, 4.4f));
    if (on) g.setGradientFill (ColourGradient (Colour (0xffffe3d2), c.x, c.y - 0.5f, colour, c.x + 3.0f, c.y + 1.6f, true));
    else    fade (g, Colour (0xff1b2127), c.y - 3.4f, Colour (0xff343d46), c.y + 3.4f);
    g.fillEllipse (ball (c, 3.4f));
}

void lcd (Graphics& g, Rect area)
{
    const Pixels px (g);
    const auto r = px (area);
    const float one = px.line (1.0f);
    fade (g, black (0.8f), r.getY(), white (0.20f), r.getBottom());
    g.drawRoundedRectangle (r.expanded (0.5f * one), 2.6f, one);
    fade (g, look().lcdBack, r.getY(), look().lcdBack.brighter (0.05f), r.getBottom());
    g.fillRoundedRectangle (r, 2.2f);
    g.setColour (look().value.withAlpha (0.10f));
    g.drawRoundedRectangle (r.reduced (0.5f * one), 2.0f, one);
}

void key (Graphics& g, Rect area, float corner, bool on, bool enabled)
{
    const Pixels px (g);
    const auto r = px (area);
    const float one = px.line (1.0f), alpha = enabled ? 1.0f : 0.55f;
    if (on) for (int i = 2; i > 0; --i) { g.setColour (look().value.withAlpha (0.10f)); g.fillRoundedRectangle (r.expanded (1.1f * (float) i), corner + (float) i); }
    g.setColour (black (0.55f * alpha)); g.fillRoundedRectangle (r.translated (0.0f, one), corner);
    g.setColour (on ? Colour (0xff62cbfb) : Colour (0xff46515d).withMultipliedAlpha (alpha)); g.fillRoundedRectangle (r, corner);
    if (on) fade (g, Colour (0xff226f9b), r.getY(), Colour (0xff174c6d), r.getBottom());
    else    fade (g, Colour (0xff303841), r.getY(), Colour (0xff232930), r.getBottom());
    g.fillRoundedRectangle (r.reduced (one), std::max (0.5f, corner - one));
}

void menuArrow (Graphics& g, Rect area)
{
    key (g, area, 2.2f, false);
    const auto c = Pixels (g) (area).getCentre();
    Path p;
    p.startNewSubPath (c.x - 2.5f, c.y - 1.2f); p.lineTo (c.x, c.y + 1.4f); p.lineTo (c.x + 2.5f, c.y - 1.2f);
    g.setColour (Colour (0xffb9c9d6));
    g.strokePath (p, juce::PathStrokeType (1.3f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
}

void raised (Graphics& g, Rect area, float corner)
{
    const Pixels px (g);
    const auto r = px (area);
    const float one = px.line (1.0f);
    for (int i = 7; i > 0; --i) { g.setColour (black (0.07f)); g.fillRoundedRectangle (r.expanded ((float) i).translated (0.0f, 2.2f), corner + (float) i); }
    fade (g, Colour (0xff59656f), r.getY(), Colour (0xff272d34), r.getBottom()); g.fillRoundedRectangle (r, corner);
    fade (g, Colour (0xff262b32), r.getY(), Colour (0xff1b1f25), r.getBottom()); g.fillRoundedRectangle (r.reduced (one), corner - one);
}

void card (Graphics& g, Rect r, const String& title)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    const auto area = px (r);
    g.setColour (black (0.35f)); g.fillRoundedRectangle (area.expanded (one), 7.0f + one);
    tile (g, rounded (area, 7.0f));
    if (title.isEmpty()) return;
    text (g, title, { r.getX() + 14.0f, r.getY() + 14.0f }, 8.6f, look().value, Face::Heavy, Align::Left);
    g.setColour (white (0.10f));
    g.fillRect (px (Rect (r.getX() + 14.0f, r.getY() + 23.0f, r.getWidth() - 28.0f, one)));
}

// ==================================================================== o que gira com o circulo
void filterPlate (Graphics& g, float degrees)
{
    const auto c = place::disc;
    const float one = Pixels (g).line (1.0f);
    const auto spin = AffineTransform::rotation (juce::degreesToRadians (degrees), c.x, c.y);

    arc (g, c, place::blendRadius, degrees - place::blendAngle, degrees + place::blendAngle, 5.6f, Colour (0xff3b4550), true);         // o sulco do Blend
    arc (g, c, place::blendRadius, degrees - place::blendAngle, degrees + place::blendAngle, 5.6f - 2 * one, Colour (0xff080a0d), true);
    arc (g, c, place::blendRadius, degrees - place::blendAngle, degrees + place::blendAngle, one, look().value.withAlpha (0.55f));

    for (float side : { -1.0f, 1.0f })                      // o fundo que liga os tres botoes de cada filtro
    {
        const float inner = side < 0 ? 23.6f : 22.0f, outer = 66.5f, half = std::acos (inner / outer);
        Path p;
        for (int i = 0; i <= 48; ++i)
        {
            const float a = -half + 2.0f * half * (float) i / 48.0f;
            const Point q (c.x + side * outer * std::cos (a), c.y + outer * std::sin (a));
            if (i == 0) p.startNewSubPath (q); else p.lineTo (q);
        }
        p.closeSubPath();
        p.applyTransform (spin);
        g.setColour (Colour (0xff15191e)); g.fillPath (p);
        g.setColour (Colour (0xff3a444f)); g.strokePath (p, juce::PathStrokeType (one));
    }
}

// ==================================================================== o painel
void strip (Graphics& g)
{
    const Pixels px (g);
    g.setColour (kGap); g.fillRect (px (Rect (0, 483, 700, 31)));
    fade (g, Colour (0xff272c33), 484, Colour (0xff1b1f25), 514); g.fillRect (px (Rect (0, 484, 700, 30)));
    g.setColour (white (0.10f)); g.fillRect (Rect (0, px (484.0f), 700, px.line (1.0f)));
    matte (g, Rect (0, 484, 700, 30), 0.022f, 37);
}

void page (Graphics& g, Rect area)
{
    fade (g, Colour (0xff23282f), area.getY(), Colour (0xff15181d), area.getBottom());
    g.fillRect (area);
    matte (g, area, 0.022f, 47);
}

namespace
{
void heading (Graphics& g, const char* s, float x, float y, Align a = Align::Centre) { text (g, utf8 (s), { x, y }, 6.2f, look().value, Face::Heavy, a); }
void row (Graphics& g, const char* s, float x)                                        { text (g, String (s).toUpperCase(), { x, place::headingRow + 0.5f }, 6.0f, kInk, Face::Heavy); }
void ends (Graphics& g, float x, const char* high, const char* low)                  { scale (g, high, { x, place::highRow + 0.5f }); scale (g, low, { x, place::lowRow }); }

void slot (Graphics& g, float centre, bool middle)
{
    const Pixels px (g);
    const float x = px (centre), one = px.line (1.0f);
    const Rect r = Rect::leftTopRightBottom (px (x - 2.0f), px (387.5f), px (x + 2.0f), px (460.0f));
    g.setColour (white (0.16f)); g.fillRoundedRectangle (r.expanded (one).translated (0.0f, 0.5f * one), 2.4f);
    g.setColour (Colour (0xff07090b)); g.fillRoundedRectangle (r.expanded (0.5f * one), 2.2f);
    for (int i = 0; i <= 4; ++i)
    {
        const float y = px (place::sliderBottom + (place::sliderTop - place::sliderBottom) * 0.25f * (float) i), w = i % 2 == 0 ? 3.4f : 2.2f;
        g.setColour (kSoft.withAlpha (i == 2 && middle ? 0.95f : i % 2 == 0 ? 0.50f : 0.28f));
        for (float side : { -1.0f, 1.0f }) g.fillRect (Rect (px (side < 0 ? x - 4.6f - w : x + 4.6f), y, px (w), one));
    }
}

void tag (Graphics& g, const char* above, const char* number, const char* below, float x)
{
    text (g, above, { x, 407.5f }, 5.8f, kSoft, Face::Heavy);
    text (g, number, { x, 421.0f }, 14.0f, look().value.withMultipliedAlpha (0.9f), Face::Title);
    if (below[0] != 0) text (g, String (below).toUpperCase(), { x, 435.0f }, 5.4f, kSoft, Face::Small);
}

void path (Graphics& g, float from, float to, float y)       // o caminho do som entre o botao, o mostrador e o numero
{
    const Pixels px (g);
    const float w = px.line (2.0f);
    g.setColour (black (0.6f));                       g.fillRect (px (Rect (from, y - 1.0f, to - from, 0)).withHeight (w + px.line (1.0f)));
    g.setColour (look().value.withAlpha (0.45f));     g.fillRect (px (Rect (from, y - 1.0f, to - from, 0)).withHeight (w));
}
}

void panel (Graphics& g)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    fade (g, kGap, kHeader, Colour (0xff07090b), kHeight);
    g.fillAll();

    // ------------------------------------------------ as chapas
    const auto state_ = Rect::leftTopRightBottom (300, 47.5f, 627, 67.5f), dice = Rect::leftTopRightBottom (307, 258, 554, kUnder);
    const auto hole = round (place::disc, kBite), above = rounded (state_.expanded (3.0f), 9.0f), below = rounded (dice.expanded (3.0f), 9.0f);
    auto area = [] (float left, float top, float right, float bottom) { return rounded (Rect::leftTopRightBottom (left, top, right, bottom), 7.0f); };
    tile (g, area (3, kTop, 57, kUnder));
    tile (g, area (60, kTop, 360, kUnder), { hole, above, below });
    tile (g, area (440, 70.5f, 555, 255), { hole });
    tile (g, area (558, kTop, 697, kUnder), { above });
    tile (g, rounded (state_, 6.5f));
    tile (g, rounded (dice, 6.5f));
    tile (g, area (3, 364, 241, 482)); tile (g, area (244, 364, 326.5f, 482)); tile (g, area (329.5f, 364, 496.5f, 482)); tile (g, area (499.5f, 364, 697, 482));

    // ------------------------------------------------ o circulo dos filtros
    {
        const auto c = place::disc;
        const auto glow = look().value;
        for (auto [w, alpha] : { std::pair { 7.0f, 0.05f }, { 4.6f, 0.09f }, { 2.6f, 0.20f } }) { g.setColour (glow.withAlpha (alpha)); g.drawEllipse (ball (c, kDisc + 0.2f), w); }
        g.setGradientFill (ColourGradient (Colour (0xff343b44), c.x - 50, c.y - 85, Colour (0xff1a1e23), c.x + 50, c.y + 90, false)); g.fillEllipse (ball (c, kDisc));
        g.setColour (glow.withAlpha (0.85f)); g.drawEllipse (ball (c, kDisc + 0.2f), std::max (one, 0.9f));
        g.setGradientFill (ColourGradient (Colour (0xff272c33), c.x, c.y - 95, Colour (0xff1f2329), c.x, c.y + 95, false)); g.fillEllipse (ball (c, kDisc - 2.2f));
        fade (g, white (0.12f), c.y - 86, black (0.45f), c.y + 86);     g.drawEllipse (ball (c, 85.6f), one);
        fade (g, Colour (0xff2b3138), c.y - 85, Colour (0xff20252b), c.y + 85); g.fillEllipse (ball (c, 85.0f));
    }
    matte (g, Rect (0, kHeader, 700, 446), 0.022f, 11);

    // ------------------------------------------------ os vidros: triangulo, quadrado, ondas do LFO e a faixa do Router
    {
        const Point a (235, 165.5f), b (289, 134), c (289, 197);
        Path t;
        t.startNewSubPath (a); t.lineTo (b); t.lineTo (c); t.closeSubPath();
        Path wide;
        juce::PathStrokeType (16.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (wide, t);
        wide.addPath (t);
        Graphics::ScopedSaveState state (g);
        glass (g, wide);
    }
    glass (g, rounded (Rect::leftTopRightBottom (616, 128.5f, 694.8f, 209.5f), 6.0f));
    glass (g, rounded (Rect::leftTopRightBottom (109, 375.2f, 160.5f, 474.2f), 5.0f));
    glass (g, rounded (Rect::leftTopRightBottom (-9, 277.5f, 709, 361), 6.0f));
    scale (g, "y", { 623.0f, 165.0f }); scale (g, "x", { 661.0f, 203.5f });

    // ------------------------------------------------ osciladores
    heading (g, "OSCILLATORS", 70, 53.5f, Align::Left);
    for (int o = 0; o < 3; ++o)
    {
        const auto c = place::pitch[o], d = place::dial[o], n = place::number[o];
        path (g, c.x + 21.0f, d.x - 36.0f, d.y);
        path (g, d.x + 36.0f, n.x - 7.0f, d.y);
        glass (g, round (px (d), place::dialRadius));
        for (int k = -2; k <= 2; ++k) tick (g, c, 45.0f * (float) k, 24.2f, k == 0 ? 27.6f : 26.6f);          // um risco a cada oitava
        knobBody (g, { c, 22.0f });
        scale (g, "-36", c.translated (-16.0f, 20.6f), Align::Right);
        scale (g, "+36", c.translated (16.5f, 20.6f), Align::Left);
        lcd (g, place::pitchLcd (c));
    }

    // ------------------------------------------------ a coluna da esquerda
    heading (g, "GLOBAL", 31.5f, 53.5f);
    lcd (g, place::tune);                               name (g, "Tune", { 31, 88.5f });
    for (auto k : { place::analog, place::glide }) knobBody (g, { k });
    name (g, "Analog", { 31, 143.0f });                 name (g, "Glide", { 31, 230.0f });
    menuArrow (g, place::cbdArrow); lcd (g, place::cbd); name (g, "CBD", { 31, 175.0f });
    Path arrows;
    arrows.addTriangle (14.4f, 241.0f, 21.6f, 241.0f, 18.0f, 237.0f); arrows.addTriangle (39.9f, 237.0f, 47.1f, 237.0f, 43.5f, 241.0f);
    g.setColour (kSoft); g.fillPath (arrows);
    lcd (g, place::bendUp); lcd (g, place::bendDown);   name (g, "Bend range", { 31.5f, 260.0f });

    // ------------------------------------------------ modos de teclado
    const float line = place::topRow;
    name (g, "poly", { place::poly.x + 7.6f, line }, Align::Left, 21.0f);
    name (g, "mono", { place::mono.x + 7.6f, line }, Align::Left, 21.0f);
    name (g, "legato", { place::legato.x + 7.6f, line }, Align::Left, 23.5f);
    lcd (g, place::voices);
    name (g, "voices", { 431.2f, line }, Align::Left, 23.6f);
    name (g, "unison", { place::unison.x + 7.6f, line }, Align::Left, 25.5f);
    menuArrow (g, place::oscStartArrow); lcd (g, place::oscStart);
    name (g, "Osc Start", { 535, line }, Align::Left, 34.0f);
    name (g, "Flt Reset", { place::fltReset.x + 7.8f, line }, Align::Left);

    // ------------------------------------------------ RND
    const float dots = place::rnd.y;
    name (g, "RND", { place::rnd.x + 8, dots }, Align::Left);
    const auto groove = px (Rect (place::rndLeft - 5.0f, dots - 1.8f, place::rndRight - place::rndLeft + 10.0f, 3.6f));
    g.setColour (white (0.14f));       g.fillRoundedRectangle (groove.translated (0.0f, one), 1.8f);
    g.setColour (Colour (0xff07090b)); g.fillRoundedRectangle (groove, 1.8f);
    name (g, "RND Int", { 431.5f, dots }, Align::Left);
    menuArrow (g, place::rndArrow); lcd (g, place::rndGroup);

    // ------------------------------------------------ volume e efeitos
    for (auto k : { place::volume, place::sine, place::distortion, place::tone, place::intensity, place::speed }) knobBody (g, { k });
    scale (g, utf8 ("-\xe2\x88\x9e"), { 505.5f, 140.0f }); scale (g, "0", { 550.0f, 121.5f }); scale (g, "+6", { 548.5f, 140.0f });
    name (g, "Volume", { place::volume.x, 149.5f });     name (g, "Sine Level", { place::sine.x, 229.5f });
    heading (g, "EFFECTS", 663, 53.5f);
    name (g, "Distortion", { place::distortion.x, 120.0f });
    scale (g, "dark", { 641.0f, 106.5f }); scale (g, "bright", { 684.5f, 106.5f }); name (g, "Tone", { place::tone.x, 114.0f });
    name (g, "Intensity", { place::intensity.x, 252.0f }); name (g, "Speed", { place::speed.x, 262.0f });
    for (auto [s, at] : { std::pair { "Soft", place::soft }, { "Hard", place::hard }, { "Chorus", place::chorus }, { "Flanger", place::flanger }, { "Phaser", place::phaser } })
        name (g, s, at.translated (8.0f, 0.0f), Align::Left);

    // ------------------------------------------------ LFOs
    for (float x : place::lfo) slot (g, x, x != place::lfo[1]);
    row (g, "EG", place::lfo[0]);   ends (g, place::lfo[0], "delay", "decay");
    row (g, "Rate", place::lfo[1]); ends (g, place::lfo[1], "high", "low");
    row (g, "Rate", place::lfo[2]); ends (g, place::lfo[2], "free", "sync");
    text (g, "WAVE", { place::waveCentre, 368.9f }, 6.0f, kInk, Face::Heavy);
    tag (g, "LFO", "1", "poly", 19.0f); tag (g, "LFO", "2", "mono", 221.0f);
    scale (g, "0", { place::lfo[0] - 11.0f, place::sliderCentre }); scale (g, "dc", { place::lfo[2] - 13.0f, place::sliderCentre });
    for (const auto& r : { place::lfo1Eg, place::lfo1Rate, place::lfo2Rate }) lcd (g, r);
    const Icon waves[] = { Icon::Triangle, Icon::SawDown, Icon::SawUp, Icon::SquareUni, Icon::SquareBi, Icon::RandomStep, Icon::RandomSmooth };
    for (int i = 0; i < 7; ++i)
    {
        const float y = place::waveRow (i);
        icon (g, waves[i], { place::waveCentre, y }, i == 3 || i == 4 ? 14.0f : 10.5f, i < 3 ? 5.4f : 6.6f, Colour (0xffb7c8d6), 1.0f);
        if (i != 3 && i != 4) continue;                                             // linha do zero, pontilhada
        const float zero = px (i == 3 ? y + 3.0f : y);
        g.setColour (kSoft);
        for (float x = px (place::waveCentre - 9.0f); x < place::waveCentre + 9.0f; x += 2.0f * one) g.fillRect (Rect (x, zero, one, one));
    }

    // ------------------------------------------------ envelopes
    for (float x : place::env1) slot (g, x, false);
    row (g, "A", place::env1[0]);
    for (float x : place::env1) ends (g, x, "long", "short");
    for (const auto* e : { place::env2, place::env3 })
    {
        const char* names[] = { "A", "D", "S", "Time", "R", "Vel" };
        const char* high[] = { "long", "long", "full", "rise", "long", "full" };
        const char* low[] = { "short", "short", "0", "fall", "short", "0" };
        for (int i = 0; i < 6; ++i) { slot (g, e[i], i == 3); row (g, names[i], e[i]); ends (g, e[i], high[i], low[i]); }
        scale (g, utf8 ("\xe2\x88\x9e"), { e[3] - 11.5f, place::sliderCentre });
    }
    tag (g, "ENV", "1", "", 266.0f); tag (g, "ENV", "2", "", 345.0f); tag (g, "ENV", "3", "vol", 515.0f);
    for (float x : { place::env1[0], place::env2[0], place::env3[0] })
    {
        scale (g, "Time", { x - 9.8f, 394.0f }, Align::Right);
        scale (g, "via Vel", { x - 9.8f, 455.0f }, Align::Right);
    }
    menuArrow (g, place::env1Arrow); lcd (g, place::env1Mode);
}

} // namespace ui::modern
