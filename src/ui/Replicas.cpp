#include "Replicas.h"

#include "Relief.h"

namespace ui::replicas
{

using es3::FamilyControl;
using es3::Synth;
using juce::AffineTransform;
using juce::Path;
using Kind = FaceSpot::Kind;

namespace
{
constexpr float kFloor = (float) (kHeight - kHeader);       // a altura de cada tela; a largura e kWidth

Colour pick (juce::uint32 classic, juce::uint32 dark) { return Colour (darkSkin() ? dark : classic); }
Colour black (float alpha) { return juce::Colours::black.withAlpha (alpha); }
Colour white (float alpha) { return juce::Colours::white.withAlpha (alpha); }
float shine() { return darkSkin() ? 0.55f : 1.0f; }         // na skin escura, as quinas brilham menos

// ==================================================================== formas
Path round (Point c, float r)                       { Path p; p.addEllipse (Rect (2 * r, 2 * r).withCentre (c)); return p; }
Path rounded (Rect r, float corner)                 { Path p; p.addRoundedRectangle (r, corner); return p; }
Path ring (Point c, float outer, float inner)       { auto p = round (c, outer); p.addEllipse (Rect (2 * inner, 2 * inner).withCentre (c)); p.setUsingNonZeroWinding (false); return p; }
void curve (Path& p, Point c, float r, float from, float to, bool fresh = true) { p.addCentredArc (c.x, c.y, r, r, 0.0f, juce::degreesToRadians (from), juce::degreesToRadians (to), fresh); }
void line (Path& p, Point a, Point b)               { p.startNewSubPath (a); p.lineTo (b); }

Path capsule (Point a, float ra, Point b, float rb)          // dois circulos ligados por retas que os tangenciam
{
    Path p;
    const float along = 90.0f + juce::radiansToDegrees (std::atan2 (b.y - a.y, b.x - a.x)), open = juce::radiansToDegrees (std::acos (juce::jlimit (-1.0f, 1.0f, (ra - rb) / a.getDistanceFrom (b))));
    curve (p, b, rb, along - open, along + open);
    curve (p, a, ra, along + open, along - open + 360.0f, false);
    p.closeSubPath();
    return p;
}
Path capsule (Point a, Point b, float r) { return capsule (a, r, b, r); }

// ==================================================================== letras
// Um texto com uma copia deslocada: gravado (luz embaixo) ou saltado (sombra embaixo)
void label (Graphics& g, const String& s, Point c, float cap, Colour colour, Face face, Colour under, Align align = Align::Centre, float degrees = 0.0f, float room = 0.0f)
{
    const float one = Pixels (g).line (0.8f);
    if (! under.isTransparent()) text (g, s, c.translated (one, one), cap, under, face, align, degrees, room);
    text (g, s, c, cap, colour, face, align, degrees, room);
}

void slanted (Graphics& g, const String& s, Point c, float cap, Colour colour, Face face, float degrees, float slant = 0.13f)
{
    juce::GlyphArrangement glyphs;
    const auto f = font (face, cap);
    glyphs.addLineOfText (f, s, -0.5f * juce::GlyphArrangement::getStringWidth (f, s), 0.5f * cap);
    g.setColour (colour);
    glyphs.draw (g, AffineTransform::shear (-slant, 0.0f).rotated (juce::degreesToRadians (degrees)).translated (c.x, c.y));
}

// Letras em volta de um botao, lidas da esquerda para a direita
void around (Graphics& g, const String& s, Point c, float r, float cap, Colour colour, Face face, float middle = 0.0f)
{
    float length = 0.0f;
    std::vector<float> widths;
    for (int i = 0; i < s.length(); ++i) { widths.push_back (textWidth (s.substring (i, i + 1) == " " ? "i" : s.substring (i, i + 1), cap, face)); length += widths.back(); }
    float a = middle - 0.5f * juce::radiansToDegrees (length / r);
    for (int i = 0; i < s.length(); ++i)
    {
        const float turn = juce::radiansToDegrees (widths[(size_t) i] / r);
        text (g, s.substring (i, i + 1), polar (c, r, a + 0.5f * turn), cap, colour, face, Align::Centre, a + 0.5f * turn + 0.001f);
        a += turn;
    }
}

// ==================================================================== pecas
// Uma tecla afundada: a sombra das bordas de cima e da esquerda cai dentro dela
void sink (Graphics& g, const Path& p, float depth, float strength)
{
    const Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (p);
    g.setColour (black (0.35f * strength));
    g.fillPath (p);
    constexpr int kSteps = 9;
    for (int i = kSteps; i > 0; --i)
    {
        const float u = (float) i / (float) kSteps;
        g.setColour (black (0.55f * strength));
        g.strokePath (p, juce::PathStrokeType (1.0f + 1.3f * depth * u), AffineTransform::translation (0.35f * depth * u, 0.35f * depth * u));
    }
}

struct KnobLook { Colour high, low, base; float rim; };

void dots (Graphics& g, Point c, float reach, Colour empty, Colour full)               // o vazio no minimo, o cheio no maximo
{
    g.setColour (empty);
    g.drawEllipse (Rect (4.2f, 4.2f).withCentre ({ c.x - reach, c.y + reach }), 1.2f);
    g.setColour (full);
    g.fillEllipse (Rect (5.6f, 5.6f).withCentre ({ c.x + reach, c.y + reach }));
}

void knob (Graphics& g, Point c, float r, const KnobLook& look)
{
    engrave (g, round (c, r + juce::jmin (3.0f, 1.0f + 0.05f * r)), 1.0f, 0.42f, 0.36f);                                     // o assento
    const Point a = c.translated (-0.7f * r, -0.7f * r), b = c.translated (0.7f * r, 0.7f * r);
    plate (g, round (c, r), { a, b, { { 0.0f, look.base }, { 1.0f, look.base } } }, { look.rim * r + 0.6f, shine(), 0.74f }, { 0.62f, 0.08f * r + 1.6f, { 0.05f * r + 1.0f, 0.06f * r + 1.2f } });
    const float cap = (1.0f - look.rim) * r;
    g.setGradientFill (juce::ColourGradient (look.high, a, look.low, b, false));
    g.fillEllipse (Rect (2 * cap, 2 * cap).withCentre (c));
}

void led (Graphics& g, Point p, float r, Colour colour)
{
    g.setColour (Colour (0xffd2ecec).withAlpha (0.65f));
    g.fillEllipse (Rect (2.7f * r, 2.7f * r).withCentre (p.translated (0.30f * r, 0.32f * r)));
    g.setColour (Colour (0xff0b1c20));
    g.fillEllipse (Rect (2.6f * r, 2.6f * r).withCentre (p.translated (-0.16f * r, -0.18f * r)));
    g.setColour (colour);
    g.fillEllipse (Rect (2 * r, 2 * r).withCentre (p));
    g.setGradientFill (juce::ColourGradient (white (0.35f), p.x - 0.4f * r, p.y - 0.5f * r, white (0.0f), p.x + 0.3f * r, p.y + 0.4f * r, true));
    g.fillEllipse (Rect (2 * r, 2 * r).withCentre (p));
}

// Um visor preto, com a borda de cima escura e a de baixo clara
void screen (Graphics& g, Rect r, float corner, Colour low, Colour back = Colour (0xff07070c))
{
    const Pixels px (g);
    r = px (r);
    g.setColour (black (0.55f));
    g.fillRoundedRectangle (r.expanded (1.6f), corner + 1.6f);
    g.setColour (low);
    g.fillRoundedRectangle (r.withTrimmedTop (2.0f).expanded (1.3f, 0.0f).withBottom (r.getBottom() + 2.0f), corner + 1.2f);
    g.setColour (back);
    g.fillRoundedRectangle (r, corner);
}

// O cursor dos trilhos: um anel de metal com o centro aceso
void thumb (Graphics& g, Point p, float r, Colour colour)
{
    auto disc = [&] (float radius, Point shift) { return Rect (2 * radius, 2 * radius).withCentre (p + shift); };
    for (int i = 4; i > 0; --i) { g.setColour (black (0.13f)); g.fillEllipse (disc (r + 0.55f * (float) i, { 0.12f * r, 0.18f * r })); }
    auto shaded = [&] (float radius, Colour high, Colour low)
    {
        juce::ColourGradient face (high, p.x - 0.72f * radius, p.y - 0.72f * radius, low, p.x + 0.72f * radius, p.y + 0.72f * radius, false);
        g.setGradientFill (face);
        g.fillEllipse (disc (radius, {}));
    };
    shaded (r, Colour (0xfff8f8f8), Colour (0xff4a4a54));
    shaded (0.68f * r, Colour (0xff2c2c33), Colour (0xffd4d4d8));
    shaded (0.42f * r, Colour (0xff17171b), Colour (0xff3a3a40));
    g.setColour (colour);
    g.fillEllipse (disc (0.30f * r, {}));
}

// ==================================================================== montagem
struct Builder
{
    Synth synth;
    std::vector<FaceSpot> list {};

    FaceSpot& put (Kind kind, const char* name, Rect area, String caption = {}, const char* second = nullptr)
    {
        FaceSpot s { kind, es3::familyControl (synth, name), second != nullptr ? es3::familyControl (synth, second) : nullptr, area, std::move (caption) };
        jassert (s.control != nullptr);
        return list.emplace_back (std::move (s));
    }
    FaceSpot& knob (const char* name, float x, float y, float r, String caption = {})
    {
        auto& s = put (Kind::Knob, name, Rect (2 * r, 2 * r).withCentre ({ x, y }), std::move (caption));
        s.centre = { x, y };
        s.radius = r;
        return s;
    }
    FaceSpot& slider (const char* name, float x, float low, float high, String caption = {}, const char* second = nullptr)      // low e high: o centro do cursor no minimo e no maximo
    {
        auto& s = put (second != nullptr ? Kind::Span : Kind::Slider, name, { x - 10.0f, high - 6.0f, 20.0f, low - high + 12.0f }, std::move (caption), second);
        s.way = { x - 1.0f, high, 2.0f, low - high };
        return s;
    }
};

// ==================================================================== RX1
namespace rx1
{
const Point kWave { 128, 73 }, kSub { 128, 191 }, kDisc { 350.5f, 132 }, kCut { 350.5f, 76 }, kReso { 350.5f, 188 }, kLfo { 109, 321 }, kRate { 217.5f, 320 }, kForm { 483.5f, 320 };
const Point kBar { 355.5f, 132 }, kThread { 347.5f, 132 };  // os centros dos dois arcos do ADSR via Vel
constexpr float kBarRadius = 109.5f, kThreadRadius = 137.0f, kTop = 74.0f, kBottom = 191.0f;
constexpr float kLow = 347.0f, kHigh = 271.0f, kViaLow = 365.0f, kViaHigh = 287.0f;
constexpr float kOuter = 43.3f, kInner = 21.6f;             // o disco do filtro
Point lamp (int i, bool left)                               { return { left ? 315.5f : 384.5f, 265.5f + 14.7f * (float) i }; }
Point onThread (float place)                                { return polar (kThread, kThreadRadius, 90.0f + 24.6f * (1.0f - 2.0f * place)); }

std::vector<FaceSpot> arrange()
{
    Builder b { Synth::Rx1 };
    auto dial = [&] (const char* name, Point c, float r, float from, float to) { auto& s = b.knob (name, c.x, c.y, r); s.from = from; s.to = to; };
    dial ("Waveform", kWave, 30, -135, 135);
    dial ("Sub", kSub, 28.5f, -67.5f, 247.5f);
    b.slider ("Osc Mix", 196, kBottom, kTop);
    auto arc = [&] (const char* name, Point c, float r, float from, float to)
    {
        auto& s = b.put (Kind::Arc, name, Rect (2 * r, 2 * r).withCentre (c));
        s.centre = c; s.radius = r; s.from = from; s.to = to;
    };
    arc ("Cutoff", kCut, 38, -90, 90);
    arc ("Resonance", kReso, 32, 270, 90);
    arc ("Drive", kDisc, 70, -120, -60);
    arc ("Key Follow", kDisc, 70, 120, 60);
    auto& slope = b.put (Kind::List, "Slope", Rect (2 * kOuter, 2 * kOuter).withCentre (kDisc));
    for (float from : { 90.0f, 180.0f, 270.0f, 0.0f })      // 12, 18, 24 e 24 fat
    {
        FaceSpot::Key key;
        curve (key.shape, kDisc, kOuter, from, from + 90);
        curve (key.shape, kDisc, kInner, from + 90, from, false);
        key.shape.closeSubPath();
        key.centre = polar (kDisc, 32.5f, from + 45);
        slope.keys.push_back (std::move (key));
    }
    b.slider ("ADSR Vel Min", 483, 189, 75, {}, "ADSR Vel Max").area = { 466, 62, 34, 140 };
    b.slider ("Amp Vel Min", 606, kBottom, kTop, {}, "Amp Vel Max").area = { 594, 66, 25, 133 };
    auto tabs = [&] (const char* name, float x, float y, float w, float h, int n, bool up, bool left)
    {
        auto& s = b.put (Kind::List, name, { x, y, w, h * (float) n });
        for (int i = 0; i < n; ++i)
        {
            const int row = up ? n - 1 - i : i;
            Path p;
            p.addRoundedRectangle (x, y + h * (float) row, w, h, 9, 9, ! left && row == 0, left && row == 0, ! left && row == n - 1, left && row == n - 1);
            s.keys.push_back ({ p, { x + 0.5f * w, y + h * ((float) row + 0.5f) } });
        }
    };
    tabs ("Octave", 8.5f, 76, 36.5f, 22, 5, true, true);
    tabs ("Amp Mode", 643, 99, 48.5f, 22, 3, false, false);
    b.slider ("Glide", 29, kLow, kHigh);
    dial ("LFO Wave", kLfo, 21, -150, 150);
    dial ("LFO Rate", kRate, 21, -120, 120);
    b.slider ("LFO Wheel Min", 300, kViaLow, kViaHigh, {}, "LFO Wheel Max");
    for (bool left : { true, false })
    {
        auto& s = b.put (Kind::List, left ? "LFO Dest" : "Mod Env Dest", {});
        for (int i = 0; i < (int) s.control->choices.size(); ++i) s.keys.push_back ({ round (lamp (i, left), 7), lamp (i, left) });
        s.area = s.keys.front().shape.getBounds().getUnion (s.keys.back().shape.getBounds());
    }
    b.slider ("Mod Env Vel Min", 401, kViaLow, kViaHigh, {}, "Mod Env Vel Max");
    dial ("Mod Env Time", kForm, 21, -120, 120);
    const char* stages[] { "Attack", "Decay", "Sustain", "Release" };
    for (int i = 0; i < 4; ++i) b.slider (stages[i], 568.5f + 35.7f * (float) i, kLow, kHigh, String (stages[i]).substring (0, 1));
    b.put (Kind::Lamp, "Filter Boost", { 22, 419, 78, 16 }, "Filter Boost");
    b.knob ("Analog", 142, 427, 13, "Analog");
    b.knob ("Tune", 202, 427, 13, "Tune");
    b.knob ("Bend Up", 262, 427, 13, "Bend Up");
    b.knob ("Bend Down", 322, 427, 13, "Bend Down");
    b.put (Kind::Screen, "Voices", { 366, 420, 46, 14 }, "Voices");
    auto& chorus = b.put (Kind::List, "Chorus", { 446, 419, 144, 17 }, "Chorus");
    for (int i = 0; i < 4; ++i) { Path p; p.addRoundedRectangle (446.0f + 36.0f * (float) i, 419, 36, 17, 6, 6, i == 0, i == 3, i == 0, i == 3); chorus.keys.push_back ({ p, { 464.0f + 36.0f * (float) i, 427.5f } }); }
    b.knob ("Out Level", 648, 427, 13, "Out Level");
    return std::move (b.list);
}

struct Inks { Colour lime, shade, ink, mint, ice, dim, low; };
Inks inks()
{
    return { pick (0xff74ee18, 0xff2d4020), pick (0xff0f6a16, 0xff0a1206), pick (0xff124a1a, 0xffc5ee9c), pick (0xffb9f3cb, 0xffa9d6b8), pick (0xffa9f0ff, 0xff8fe0f6), pick (0xff4fa58c, 0xff39705f), pick (0xff061c1a, 0xff040b0a) };
}

// Um trilho: duas paredes pretas e o fundo claro entre elas
void track (Graphics& g, const Path& p, Colour inside)
{
    g.setColour (Colour (0xff07120e)); g.strokePath (p, juce::PathStrokeType (6.6f));
    g.setColour (inside);              g.strokePath (p, juce::PathStrokeType (2.6f));
}

// A seta azul do painel de cima: a ponta encosta no trilho e as costas curvas ficam na sombra
void arrow (Graphics& g, Point tip, float degrees, float size = 19.0f)
{
    const float half = 27.0f;                               // meia abertura
    Path wedge, back;
    wedge.startNewSubPath (tip); wedge.lineTo (polar (tip, size, degrees + 180.0f - half)); curve (wedge, tip, size, degrees + 180.0f - half, degrees + 180.0f + half, false); wedge.closeSubPath();
    curve (back, tip, size, degrees + 180.0f - half, degrees + 180.0f + half); curve (back, tip, size - 3.4f, degrees + 180.0f + half, degrees + 180.0f - half, false); back.closeSubPath();
    for (int i = 3; i > 0; --i) { g.setColour (black (0.12f)); g.strokePath (wedge, juce::PathStrokeType (1.2f * (float) i), AffineTransform::translation (1.4f, 1.9f)); }
    g.setGradientFill (juce::ColourGradient (Colour (0xfff2ffff), tip.x - 6, tip.y - 9, Colour (0xff94dcf8), tip.x + 8, tip.y + 10, false)); g.fillPath (wedge);
    g.setColour (Colour (0xff2c66ae)); g.fillPath (back);
    g.setColour (Colour (0xff0d2f4c)); g.strokePath (wedge, juce::PathStrokeType (0.8f));
}

// O triangulo verde do painel de baixo
void wedge (Graphics& g, Point tip, float degrees, float length, float half, Colour colour)
{
    Path p;
    const Point base = polar (tip, length, degrees + 180.0f);
    p.startNewSubPath (tip); p.lineTo (polar (base, half, degrees - 90.0f)); p.lineTo (polar (base, half, degrees + 90.0f)); p.closeSubPath();
    g.setColour (black (0.7f)); g.strokePath (p, juce::PathStrokeType (1.8f));
    g.setColour (colour); g.fillPath (p);
}

void ticks (Graphics& g, Point c, float inner, float outer, float from, float to, float step, Colour colour, float width = 1.2f)
{
    g.setColour (colour);
    for (float a = from; a <= to + 0.01f; a += step) g.drawLine ({ polar (c, inner, a), polar (c, outer, a) }, width);
}

void still (Graphics& g, const std::vector<FaceSpot>& list)
{
    const auto c = inks();
    const Pixels px (g);
    const float one = px.line (1.2f);
    // ------------------------------------------------ a parte de baixo: verde-azulado, com uma malha de losangos
    juce::ColourGradient teal (pick (0xff1c5749, 0xff12302a), 0, 0, pick (0xff071f1d, 0xff050d0d), kWidth, 40, false);
    teal.addColour (0.33, pick (0xff124238, 0xff0c231f)); teal.addColour (0.62, pick (0xff0b2f2a, 0xff081816));
    g.setGradientFill (teal); g.fillRect (Rect (0, 0, kWidth, kFloor));
    {
        Path mesh;
        for (float x = -570; x < kWidth; x += 15.0f) { line (mesh, { x, 205 }, { x + 540, kFloor }); line (mesh, { x, kFloor }, { x + 540, 205 }); }
        auto drawn = [&] (Colour colour, float most, float shift)
        {
            juce::ColourGradient fade (colour.withAlpha (most), 0, 0, colour.withAlpha (most), kWidth, 0, false);
            fade.addColour (0.30, colour.withAlpha (0.35f * most)); fade.addColour (0.42, colour.withAlpha (0.0f)); fade.addColour (0.62, colour.withAlpha (0.0f)); fade.addColour (0.76, colour.withAlpha (0.6f * most));
            g.setGradientFill (fade); g.strokePath (mesh, juce::PathStrokeType (one), AffineTransform::translation (0, shift));
        };
        drawn (juce::Colours::black, 0.42f, 0.0f);
        drawn (pick (0xff7fc4b0, 0xff4f8073), 0.13f, 1.1f);
    }
    g.setGradientFill (juce::ColourGradient (black (0.0f), 0, 392, black (0.42f), 0, kFloor, false)); g.fillRect (Rect (0, 392, kWidth, kFloor - 392));

    // ------------------------------------------------ a chapa verde
    Path plateShape, brink;
    brink.startNewSubPath (-9, 222); brink.quadraticTo (350, 278, 709, 224);
    plateShape = brink; plateShape.lineTo (709, -9); plateShape.lineTo (-9, -9); plateShape.closeSubPath();
    for (int i = 6; i > 0; --i) { g.setColour (black (0.10f)); g.strokePath (brink, juce::PathStrokeType (1.8f * (float) i), AffineTransform::translation (0, 2.5f)); }
    {
        const Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (plateShape);
        g.fillAll (c.lime);
        const Colour deep = pick (0xff40e71a, 0xff1f3313), pale = pick (0xff92f728, 0xff3f5628), clear = c.lime.withAlpha (0.0f);
        auto shape = [] (auto&& make) { Path p; make (p); p.closeSubPath(); return p; };
        auto fill = [&] (const Path& p, Colour a, Point from, Colour z, Point to) { g.setGradientFill (juce::ColourGradient (a, from, z, to, false)); g.fillPath (p); };
        fill (shape ([] (Path& p) { p.startNewSubPath (212, 74); p.quadraticTo (262, 76, 322, 104); p.lineTo (322, 162); p.quadraticTo (262, 189, 212, 191); }), deep, { 240, 78 }, pale, { 240, 186 });             // o feixe do Mix ao filtro
        fill (shape ([] (Path& p) { p.startNewSubPath (380, 94); p.quadraticTo (440, 84, 474, 58); p.quadraticTo (436, 132, 474, 206); p.lineTo (560, 262); p.lineTo (300, 262); p.quadraticTo (346, 224, 380, 178); }), clear, { 322, 236 }, deep, { 408, 168 });
        const auto dome = shape ([] (Path& p) { p.startNewSubPath (604, 27); curve (p, { 604, 132 }, 105, 0, -180, false); p.applyTransform (AffineTransform::scale (1.45f, 1.0f, 604, 132)); p.lineTo (720, 237); p.lineTo (720, 27); });    // o amplificador
        fill (dome, clear, { 604, 40 }, pale, { 604, 84 });
        juce::ColourGradient lobe (deep, 505, 50, deep.withAlpha (0.0f), 610, 120, false);
        lobe.addColour (0.25, deep); lobe.addColour (0.85, deep.withAlpha (0.0f));
        g.setGradientFill (lobe); g.fillPath (dome);
        fill (shape ([] (Path& p) { p.startNewSubPath (592, 74); curve (p, { 592, 132 }, 58, 0, -180, false); p.applyTransform (AffineTransform::scale (1.3f, 1.0f, 592, 132)); p.lineTo (592, 190); }), pale, { 560, 84 }, deep.interpolatedWith (c.lime, 0.4f), { 560, 186 });
        fill (round (kDisc, 56), pale.withAlpha (0.75f), { 310, 90 }, c.lime.withAlpha (0.75f), { 390, 180 });
        fill (shape ([] (Path& p) { curve (p, kCut, 55, -92, 80); curve (p, kCut, 34, 80, -92, false); }), pick (0xff2fce22, 0xff182a0f), { 312, 40 }, clear, { 396, 60 });
        fill (shape ([] (Path& p) { curve (p, kCut, 33, -90, 90); }), pale, { 330, 50 }, deep, { 384, 84 });
        fill (shape ([] (Path& p) { curve (p, kReso, 38, 270, 200); curve (p, kReso, 25, 200, 270, false); }), pick (0xff2fce22, 0xff182a0f), { 316, 196 }, clear, { 352, 226 });
        g.setColour (c.shade.withAlpha (0.75f));
        g.strokePath (brink, juce::PathStrokeType (7.0f)); // a espessura da borda
    }
    Path lines;
    lines.startNewSubPath (8.5f, 226); lines.lineTo (8.5f, 68); lines.quadraticTo (9, 38, 46, 33); lines.quadraticTo (355, -9, 662, 37); lines.quadraticTo (691, 41, 692, 70); lines.lineTo (692, 228);
    curve (lines, kDisc, 56, -34, 34); curve (lines, kDisc, 56, 128, 180); curve (lines, kWave, 47, 84, 205); curve (lines, kSub, 47, -75, 5);
    engrave (g, lines, 1.0f, 0.42f, 0.55f);
    auto bed = [&] (Rect r, bool left)                      // o encaixe das teclas dos lados
    {
        auto shape = [&] (float in) { Path p; const Rect q = r.expanded (in); p.addRoundedRectangle (q.getX(), q.getY(), q.getWidth(), q.getHeight(), 10 + in, 10 + in, ! left, left, ! left, left); return p; };
        plate (g, shape (2.6f), { {}, { 1, 1 }, { { 0.0f, c.shade } } }, { 1.2f, 0.7f, 0.5f, false, true });
        g.setColour (c.low); g.fillPath (shape (0.4f));
    };
    bed ({ -12, 76, 57, 110 }, true);
    bed ({ 643, 99, 70, 66 }, false);

    // ------------------------------------------------ letras da chapa
    const Colour glow = pick (0x40ffffff, 0x80000000), letters = c.mint, under = black (0.55f);
    auto name = [&] (const String& s, float x, float y, float cap = 8.0f) { label (g, s, { x, y }, cap, c.ink, Face::Book, glow); };
    auto small = [&] (const String& s, float x, float y) { name (s, x, y, 6.6f); };
    auto raised = [&] (const String& s, float x, float y)
    {
        text (g, s, { x + 1.0f, y + 1.1f }, 9.0f, c.shade.withAlpha (0.45f), Face::Title);
        text (g, s, { x - 0.7f, y - 0.7f }, 9.0f, white (darkSkin() ? 0.16f : 0.55f), Face::Title);
        text (g, s, { x, y }, 9.0f, c.lime.interpolatedWith (c.shade, darkSkin() ? 0.0f : 0.10f), Face::Title);
    };
    raised ("Oscillator", 77, 132); raised ("Amplifier", 553, 132);
    name ("Wave", 186, 64); name ("Mix", 175, 132.5f); name ("Sub", 190, 202); name ("Drive", 251, 132); name ("Cutoff", 350.5f, 62); name ("Resonance", 350.5f, 236); name ("Key", 447, 132); name ("ADSR via Vel", 520, 205); name ("Level via Vel", 652, 183);
    small ("full", 263, 95); small ("0", 269, 172); small ("0", 292, 71); small ("open", 416, 71); small ("0", 306, 193); small ("full", 398, 193); small ("1", 429, 95); small ("0", 430, 172); small ("+", 448, 64); small ("-", 448, 200); small ("0", 502, 132); small ("full", 578, 82); small ("0", 580, 184);
    text (g, "RX1", { 251, 215 }, 22.0f, pick (0xff13261a, 0xffd8f5b8), Face::Title);

    // ------------------------------------------------ os dois botoes, os arcos e os trilhos de cima
    for (Point at : { kWave, kSub })
    {
        const float r = at == kWave ? 30.0f : 28.5f;
        Path dark, bright;
        curve (dark, at, r + 1.6f, -115, 25); curve (bright, at, r + 1.8f, 75, 205);
        g.setColour (pick (0xff1f9c1c, 0xff101c0a)); g.strokePath (dark, juce::PathStrokeType (3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (pick (0xffc3ff52, 0xff4c6a30)); g.strokePath (bright, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::ColourGradient ball (pick (0xffb4fb62, 0xff50703a), at.x - 11, at.y - 13, pick (0xff55e814, 0xff24371a), at.x + 17, at.y + 20, true);
        g.setGradientFill (ball); g.fillEllipse (Rect (2 * r, 2 * r).withCentre (at));
        g.setColour (c.shade); g.drawEllipse (Rect (2 * r - 2.6f, 2 * r - 2.6f).withCentre (at), 2.8f);
    }
    ticks (g, kWave, 30, 34, -135, 135, 45, c.shade); ticks (g, kSub, 28, 32, -67.5f, 247.5f, 45, c.shade);
    const auto& wave = list[0];
    auto shown = [&] (Icon i, Point at, float w = 13.0f, float h = 8.0f) { icon (g, i, at, w, h, c.ink, 1.1f); };
    for (auto [i, v] : { std::pair { Icon::Triangle, 0.0f }, { Icon::Saw, 1.0f }, { Icon::Square, 2.0f }, { Icon::ThinPulse, 101.0f } }) shown (i, polar (kWave, 44, wave.angle (placeOf (*wave.control, v))));
    const auto& sub = list[1];
    auto around8 = [&] (int i) { return polar (kSub, 44.5f, sub.angle ((float) i / 7.0f)); };
    shown (Icon::Square, around8 (0), 11); shown (Icon::Square, around8 (1), 17); shown (Icon::Pulse, around8 (2), 17); shown (Icon::Pulse, around8 (3), 11); shown (Icon::Saw, around8 (4), 12); small ("OFF", around8 (5).x + 1, around8 (5).y - 1); shown (Icon::RandomStep, around8 (6), 14, 9); small ("EXT", around8 (7).x - 2, around8 (7).y);
    Path cut, reso, drive, key, bar, straight;
    curve (cut, kCut, 45, -90, 90); curve (reso, kReso, 26, 270, 90); curve (drive, kDisc, 62, -120, -60); curve (key, kDisc, 62, 60, 120); curve (bar, kBar, kBarRadius, 90 - 31.4f, 90 + 31.4f);
    line (straight, { 208.5f, kTop }, { 208.5f, kBottom }); line (straight, { 594, kTop }, { 594, kBottom });
    for (const auto* p : { &cut, &reso, &drive, &key, &bar, &straight }) track (g, *p, c.dim);
    Path thin;                                              // por onde a base das setas corre
    curve (thin, kCut, 33.5f, -90, 90); curve (thin, kReso, 35.5f, 270, 90); curve (thin, kDisc, 76, -120, -60); curve (thin, kDisc, 76, 60, 120); curve (thin, kThread, kThreadRadius, 90 - 29.3f, 90 + 29.3f); line (thin, { 192.5f, kTop }, { 192.5f, kBottom }); line (thin, { 609.5f, kTop }, { 609.5f, kBottom });
    g.setColour (pick (0x70e6ff9a, 0x30c5ee9c)); g.strokePath (thin, juce::PathStrokeType (1.0f), AffineTransform::translation (1.2f, 0.6f));
    g.setColour (Colour (0xff07120e)); g.strokePath (thin, juce::PathStrokeType (1.6f));
    ticks (g, kCut, 49, 52, -90, 90, 18, c.shade); ticks (g, kReso, 30, 33, 90, 270, 18, c.shade); ticks (g, kDisc, 66, 69, -120, -60, 10, c.shade); ticks (g, kDisc, 66, 69, 60, 120, 10, c.shade); ticks (g, kBar, 113.5f, 117, 90 - 31.4f, 90 + 31.4f, 6.28f, c.shade);
    for (int i = 0; i <= 12; ++i) { const float y = kTop + (kBottom - kTop) * (float) i / 12.0f, w = i % 6 == 0 ? 5.0f : 3.0f; g.fillRect (px (Rect (204.5f - w, y - 0.6f, w, 1.2f))); g.fillRect (px (Rect (598, y - 0.6f, w, 1.2f))); }

    // o disco do filtro
    g.setColour (pick (0xffb9ff5a, 0xff4c6a30)); g.drawEllipse (Rect (2 * kOuter + 3.4f, 2 * kOuter + 3.4f).withCentre (kDisc.translated (0.6f, 0.8f)), 1.4f);
    g.setGradientFill (juce::ColourGradient (pick (0xff2b5f59, 0xff17332f), 320, 100, pick (0xff12302f, 0xff0a1818), 382, 168, false)); g.fillEllipse (Rect (2 * kOuter, 2 * kOuter).withCentre (kDisc));

    // ------------------------------------------------ a parte de baixo
    Path frames;
    frames.startNewSubPath (8.5f, 226); frames.lineTo (8.5f, 378); frames.quadraticTo (8.5f, 391, 21, 391); frames.lineTo (288, 391); frames.quadraticTo (306.5f, 390, 306.5f, 370); frames.lineTo (306.5f, 262); frames.quadraticTo (306, 252, 300, 246);
    frames.startNewSubPath (396, 372); frames.quadraticTo (397, 390, 414, 391); frames.lineTo (680, 391); frames.quadraticTo (692, 391, 692, 379); frames.lineTo (692, 228);
    frames.startNewSubPath (546, 240); frames.quadraticTo (549.5f, 246, 549.5f, 254); frames.lineTo (549.5f, 366); frames.quadraticTo (549.5f, 384, 537, 391);
    frames.addRoundedRectangle (Rect (8.5f, 399, 683.5f, 68), 11);
    g.setColour (black (0.5f)); g.strokePath (frames, juce::PathStrokeType (1.6f), AffineTransform::translation (1.4f, 1.4f));
    g.setGradientFill (juce::ColourGradient (pick (0xffa9ecd4, 0xff5f9584), 0, 300, pick (0xff6fb3a0, 0xff3f6a5e), 400, 390, false)); g.strokePath (frames, juce::PathStrokeType (1.5f));
    g.setColour (black (0.55f)); g.fillRect (px (Rect (45, 233, 1.6f, 140)));
    auto say2 = [&] (const String& s, float x, float y, float cap = 7.2f, Align align = Align::Centre) { label (g, s, { x, y }, cap, letters, Face::Book, under, align); };
    auto heading = [&] (const String& s, float x, float y) { label (g, s, { x, y }, 8.8f, letters, Face::Title, under); };
    heading ("Glide", 27, 380); heading ("Low Frequency Oscillator", 172, 380); heading ("Router", 350, 386); heading ("Mod Envelope", 480, 380);
    say2 ("long", 29, 260, 6.6f); say2 ("short", 29, 358, 6.6f); say2 ("Int via Whl", 272, 260); say2 ("full", 290, 277, 6.6f); say2 ("0", 291, 375, 6.6f); say2 ("Int via Vel", 428, 260); say2 ("full", 411, 277, 6.6f); say2 ("0", 409, 375, 6.6f);
    say2 ("Wave", 109, 321, 8.0f); say2 ("Rate", 217.5f, 320, 8.0f); say2 ("Form", 483.5f, 320, 8.0f); say2 ("0", 217.5f, 283, 7.0f); say2 ("sync", 180, 338); say2 ("free", 255, 338); say2 ("full", 483.5f, 283, 7.0f); say2 ("decay", 443, 338); say2 ("attack", 526, 338);
    const auto& targets = es3::familyControl (Synth::Rx1, "Mod Env Dest")->choices;
    for (int i = 0; i < (int) targets.size(); ++i) label (g, utf8 (targets[(size_t) i]), { 350, lamp (i, true).y }, 7.2f, letters, Face::Book, under, Align::Centre, 0.0f, 51.0f);

    auto dial = [&] (Point at, float r, float from, float to)
    {
        Path p;
        curve (p, at, r, from, to);
        g.setColour (pick (0xff8fd6c0, 0xff578c7c)); g.strokePath (p, juce::PathStrokeType (1.0f), AffineTransform::translation (0.9f, 0.9f));
        g.setColour (Colour (0xff030b0a)); g.strokePath (p, juce::PathStrokeType (1.9f));
    };
    dial (kLfo, 20.5f, 0, 360); dial (kRate, 20.5f, -122, 122); dial (kForm, 20.5f, -122, 122);
    ticks (g, kLfo, 24, 29.5f, -150, 150, 50, letters, 1.4f);
    const Icon shapes[] { Icon::Triangle, Icon::SawUp, Icon::SawDown, Icon::SquareBi, Icon::RandomStep, Icon::RandomSmooth };
    for (int i = 0; i < 6; ++i) icon (g, shapes[i], polar (kLfo, 39, -150.0f + 50.0f * (float) i), 13, 7, letters, 1.1f);
    { const auto at = polar (kLfo, 39, 150); say2 ("EXT", at.x + 2, at.y); }
    for (Point at : { kRate, kForm })
    {
        ticks (g, at, 25, 29.5f, -120, 120, 10, Colour (0xff030b0a));
        const Rect r = Rect (54, 13).withCentre ({ at.x, 356 });
        g.setColour (pick (0xff6fb08e, 0xff3f6a5e)); g.fillRoundedRectangle (r.translated (1.1f, 1.1f), 2.0f);
        g.setColour (pick (0xff12361c, 0xff0a1c10)); g.fillRoundedRectangle (r, 2.0f);
    }
    auto rail = [&] (float x, float low, float high, bool left, int n)                         // o trilho e a escala apagada; left: a escala fica a esquerda
    {
        g.setColour (Colour (0xff020908)); g.fillRect (px (Rect (x - 1.4f, high - 5, 2.8f, low - high + 10)));
        g.setColour (pick (0xff6fb3a0, 0xff3f6a5e)); g.fillRect (px (Rect (x + 1.6f, high - 5, one, low - high + 10)));
        for (int i = 0; i <= n; ++i) { const float w = i % (n / 2) == 0 ? 7.0f : 3.6f; g.setColour (Colour (0xff020908)); g.fillRect (px (Rect (left ? x - 8.0f - w : x + 8.0f, low + (high - low) * (float) i / (float) n - 0.6f, w, 1.3f))); }
    };
    for (const auto& s : list)
    {
        if (s.kind == Kind::Slider && s.area.getY() > 240.0f)
        {
            rail (s.way.getCentreX(), kLow, kHigh, true, 16);
            if (s.caption.isEmpty()) continue;
            const float x = s.way.getCentreX() - 3.0f;
            const bool sustain = s.caption == "S";
            say2 (sustain ? "full" : "long", x, 260, 6.6f); say2 (sustain ? "0" : "short", x, 358, 6.6f);
            text (g, s.caption, { x + 0.9f, 380.9f }, 9.6f, under, Face::Title); text (g, s.caption, { x, 380 }, 9.6f, letters, Face::Title);
        }
        if (s.kind == Kind::Span && s.area.getY() > 240.0f) rail (s.way.getCentreX(), kViaLow, kViaHigh, s.way.getX() < 350.0f, 16);
        if (s.kind == Kind::Knob && s.radius < 15.0f) { dial (s.centre, 12.5f, -138, 138); say2 (s.caption, s.centre.x, 453, 7.0f); }
        if (s.kind == Kind::Screen) { g.setColour (pick (0xff6fb08e, 0xff3f6a5e)); g.fillRoundedRectangle (s.area.translated (1.1f, 1.1f), 2.0f); g.setColour (pick (0xff12361c, 0xff0a1c10)); g.fillRoundedRectangle (s.area, 2.0f); say2 (s.caption, s.area.getCentreX(), 453, 7.0f); }
        if (s.kind == Kind::Lamp) say2 (s.caption, s.area.getX() + 18.0f, s.area.getCentreY(), 7.0f, Align::Left);
        if (s.caption == "Chorus") say2 (s.caption, s.area.getCentreX(), 453, 7.0f);
    }
}

void bulb (Graphics& g, Point p, bool on)
{
    g.setColour (Colour (0xff030b0a)); g.fillEllipse (Rect (13, 13).withCentre (p));
    g.setColour (pick (0xffa9ecd4, 0xff6da392)); g.drawEllipse (Rect (10.6f, 10.6f).withCentre (p), 1.3f);
    if (on) { g.setColour (Colour (0x3080ff90)); g.fillEllipse (Rect (17, 17).withCentre (p)); }
    g.setGradientFill (juce::ColourGradient (on ? Colour (0xffe0ffe0) : pick (0xff3c5a52, 0xff263b36), p.translated (-1.4f, -1.6f), on ? Colour (0xff52f06a) : pick (0xff1d352f, 0xff12201d), p.translated (2.6f, 2.8f), true));
    g.fillEllipse (Rect (7.2f, 7.2f).withCentre (p));
}

void moving (Graphics& g, const FaceSpot& s, float v, float w)
{
    const auto c = inks();
    const Colour green (0xff7dfb7f), lit (0xffd6ffe2), glowing (0xffbdf57e);
    const auto name = s.control != nullptr ? String (s.control->name) : String();
    const float at = s.control != nullptr && s.kind != Kind::List ? placeOf (*s.control, v) : 0.0f, to = s.second != nullptr ? placeOf (*s.second, w) : 0.0f, a = s.angle (at);
    const Pixels px (g);
    auto shine = [&] (const Path& p) { g.setColour (c.ice); g.strokePath (p, juce::PathStrokeType (2.8f)); };
    switch (s.kind)
    {
        case Kind::Knob:
            if (s.centre.y < 230.0f)                        // os dois de cima: a seta azul dentro da bola
            {
                if (const float square = s.angle (placeOf (*s.control, 2.0f)); name == "Waveform" && a > square + 1.0f)
                {
                    Path p;
                    curve (p, s.centre, 28.7f, square, a);
                    g.setColour (Colour (0xff07120e)); g.strokePath (p, juce::PathStrokeType (5.4f));
                    g.setColour (c.ice); g.strokePath (p, juce::PathStrokeType (3.0f));
                }
                Path p;
                const Point tip = polar (s.centre, 23.5f, a);
                p.startNewSubPath (tip); p.lineTo (polar (tip, 21, a + 180.0f - 23.0f)); curve (p, tip, 21, a + 180.0f - 23.0f, a + 180.0f + 23.0f, false); p.closeSubPath();
                g.setGradientFill (juce::ColourGradient (Colour (0xffdcfbff), tip, Colour (0xff8adcf8), polar (tip, 21, a + 180.0f), false)); g.fillPath (p);
                g.setColour (c.shade.withAlpha (0.55f)); g.strokePath (p, juce::PathStrokeType (0.8f));
                break;
            }
            if (s.radius > 15.0f && name != "LFO Wave")     // Rate e Form: a escala acesa do meio ate o valor, e o numero embaixo
            {
                for (float t = 0.0f; std::fabs (t) <= std::fabs (a) + 0.5f; t += a < 0.0f ? -10.0f : 10.0f) ticks (g, s.centre, t == 0.0f ? 24.5f : 25.0f, t == 0.0f ? 31.0f : 29.5f, t, t, 10, lit, 1.4f);
                text (g, utf8 (s.control->text (std::fabs (v) < 1.0e-4f || name == "LFO Rate" ? v : std::fabs (v))), { s.centre.x, 356 }, 7.4f, glowing, Face::Book, Align::Centre, 0.0f, 50.0f);
            }
            wedge (g, polar (s.centre, s.radius > 15.0f ? (name == "LFO Wave" ? 19.0f : 24.0f) : 11.5f, a), a, s.radius > 15.0f ? 9.0f : 7.0f, s.radius > 15.0f ? 4.6f : 3.6f, green);
            break;
        case Kind::Arc:
        {
            Path p;
            const bool cut = name == "Cutoff", reso = name == "Resonance";
            curve (p, s.centre, cut ? 45.0f : reso ? 26.0f : 62.0f, s.from, a);
            shine (p);
            arrow (g, polar (s.centre, cut ? 43.0f : reso ? 28.0f : 64.5f, a), cut ? a : a + 180.0f, cut || reso ? 17.0f : 19.0f);
            break;
        }
        case Kind::Slider:
        {
            const float y = s.way.getBottom() - s.way.getHeight() * at, x = s.way.getCentreX();
            if (name == "Osc Mix")
            {
                Path p;
                line (p, { 208.5f, y }, { 208.5f, kBottom });
                shine (p);
                arrow (g, { 205.5f, y }, 90);
                break;
            }
            for (int i = 0; i <= 16; ++i)                   // a escala acesa ate o valor
                if (const float t = kLow + (kHigh - kLow) * (float) i / 16.0f; t >= y - 0.5f) { const float long_ = i % 8 == 0 ? 7.0f : 3.6f; g.setColour (lit); g.fillRect (px (Rect (x - 8.0f - long_, t - 0.6f, long_, 1.3f))); }
            wedge (g, { x - 6.0f, y }, -90, 10, 5.0f, green);
            break;
        }
        case Kind::Span:
        {
            const float low = s.way.getBottom() - s.way.getHeight() * at, high = s.way.getBottom() - s.way.getHeight() * to;
            if (name == "ADSR Vel Min")                     // as duas meias setas correm pelo arco
            {
                const float p0 = 90.0f + 24.6f * (1.0f - 2.0f * at), p1 = 90.0f + 24.6f * (1.0f - 2.0f * to);
                Path value, band;
                curve (value, kBar, kBarRadius, 90.0f + 31.4f * (1.0f - 2.0f * at), 90.0f + 31.4f * (1.0f - 2.0f * to)); shine (value);
                curve (band, kThread, kThreadRadius + 1.5f, p0, p1);
                g.setColour (Colour (0xff0d2f4c)); g.strokePath (band, juce::PathStrokeType (8.6f));
                g.setColour (Colour (0xff63d9fb)); g.strokePath (band, juce::PathStrokeType (7.0f));
                for (bool upper : { false, true })
                {
                    const Point q = onThread (upper ? to : at);
                    const float turn = (upper ? p1 : p0) - 90.0f, way = upper ? -1.0f : 1.0f;
                    Path p;
                    p.startNewSubPath (-12, 0); p.lineTo (8, 11.5f * way); p.lineTo (8, 0); p.closeSubPath();
                    const auto placed = AffineTransform::rotation (juce::degreesToRadians (turn)).translated (q.x, q.y);
                    g.setColour (black (0.25f)); g.strokePath (p, juce::PathStrokeType (2.4f), placed.translated (1.3f, 1.7f));
                    g.setColour (upper ? Colour (0xffd9f8ff) : Colour (0xffb4eaff)); g.fillPath (p, placed);
                    g.setColour (Colour (0xff0d2f4c)); g.strokePath (p, juce::PathStrokeType (0.9f), placed);
                }
                break;
            }
            const bool up = s.way.getY() < 230.0f, left = up || s.way.getX() < 350.0f;                 // left: as pontas apontam para a esquerda
            const float x = s.way.getCentreX(), side = left ? 1.0f : -1.0f, tip = up ? 597.5f : x - side * 6.0f, back = up ? 616.0f : x + side * 5.0f, height = up ? 11.0f : 8.0f;
            if (up) { Path p; line (p, { 594, high }, { 594, low }); shine (p); }
            else for (int i = 0; i <= 16; ++i)
                if (const float t = kViaLow + (kViaHigh - kViaLow) * (float) i / 16.0f; t >= std::min (low, high) - 0.5f && t <= std::max (low, high) + 0.5f)
                    { const float long_ = i % 8 == 0 ? 7.0f : 3.6f; g.setColour (lit); g.fillRect (px (Rect (left ? x - 8.0f - long_ : x + 8.0f, t - 0.6f, long_, 1.3f))); }
            const Rect band = Rect::leftTopRightBottom (std::min (back, back - side * (up ? 8.0f : 6.0f)), std::min (low, high), std::max (back, back - side * (up ? 8.0f : 6.0f)), std::max (low, high));
            g.setColour (up ? Colour (0xff0d2f4c) : Colour (0xff030b0a)); g.fillRect (band.expanded (0.8f, 0.0f));
            g.setColour (up ? Colour (0xff63d9fb) : green); g.fillRect (band);
            for (bool upper : { false, true })
            {
                const float y = upper ? high : low, way = upper ? -height : height;
                Path p;
                p.startNewSubPath (tip, y); p.lineTo (back, y + way); p.lineTo (back, y); p.closeSubPath();
                g.setColour (up ? Colour (0xff0d2f4c) : Colour (0xff030b0a)); g.strokePath (p, juce::PathStrokeType (1.6f));
                g.setColour (! up ? green : upper ? Colour (0xffd9f8ff) : Colour (0xffb4eaff)); g.fillPath (p);
            }
            break;
        }
        case Kind::Lamp:
            bulb (g, { s.area.getX() + 8.0f, s.area.getCentreY() }, v > 0.5f);
            break;
        case Kind::Screen:
            text (g, utf8 (s.control->text (v)), s.area.getCentre(), 7.4f, glowing, Face::Book, Align::Centre, 0.0f, s.area.getWidth() - 5.0f);
            break;
        case Kind::List:
            for (int i = 0; i < (int) s.keys.size(); ++i)
            {
                const auto& key = s.keys[(size_t) i];
                const bool on = i == s.keyOf (v);
                if (name.endsWith ("Dest")) { bulb (g, key.centre, on); continue; }
                const Rect r = key.shape.getBounds();
                if (on) g.setGradientFill (juce::ColourGradient (Colour (0xff57c9f7), r.getX(), r.getY(), Colour (0xffc9fbff), r.getX() + 0.5f * r.getWidth(), r.getBottom(), false));
                else g.setGradientFill (juce::ColourGradient (pick (0xff2f6a60, 0xff1a3a35), r.getX(), r.getY(), pick (0xff163b38, 0xff0c1f1e), r.getX(), r.getBottom(), false));
                g.fillPath (key.shape);
                g.setColour (pick (0xff8fd0bf, 0xff4a7a6d)); g.strokePath (key.shape, juce::PathStrokeType (1.0f));
                const Colour ink = on ? Colour (0xff04100e) : pick (0xffbdeadb, 0xff9cc8b8);
                if (name == "Slope")
                {
                    const float turn = i == 3 ? 45.0f : i == 2 ? -45.0f : i == 0 ? -45.0f : 45.0f;
                    const bool two = i >= 2;
                    text (g, i == 0 ? "12dB" : i == 1 ? "18dB" : "24dB", polar (kDisc, two ? 36.2f : 32.5f, i == 0 ? 135.0f : i == 1 ? 225.0f : i == 2 ? -45.0f : 45.0f), 7.2f, ink, Face::Title, Align::Centre, turn);
                    if (two) text (g, i == 2 ? "classic" : "fat", polar (kDisc, 27.0f, i == 2 ? -45.0f : 45.0f), 5.8f, ink, Face::Title, Align::Centre, turn);
                }
                else text (g, name == "Octave" ? utf8 (s.control->choices[(size_t) i]) + "'" : utf8 (s.control->choices[(size_t) i]), key.centre, name == "Octave" ? 9.0f : 7.6f, ink, Face::Title, Align::Centre, 0.0f, r.getWidth() - 4.0f);
            }
            if (name == "Slope")
            {
                g.setGradientFill (juce::ColourGradient (pick (0xff24504c, 0xff142a28), kDisc.x - 12, kDisc.y - 14, pick (0xff0c2222, 0xff071212), kDisc.x + 12, kDisc.y + 16, false)); g.fillEllipse (Rect (2 * kInner, 2 * kInner).withCentre (kDisc));
                g.setColour (pick (0xff8fd0bf, 0xff4a7a6d)); g.drawEllipse (Rect (2 * kInner, 2 * kInner).withCentre (kDisc), 1.0f);
                g.setColour (Colour (0xff050f0e)); g.drawEllipse (Rect (2 * kOuter + 0.6f, 2 * kOuter + 0.6f).withCentre (kDisc), 2.2f);
                text (g, "Filter", kDisc, 8.6f, pick (0xffe9f56c, 0xffd3e59a), Face::Title);
            }
            break;
        default: break;
    }
}
}

// ==================================================================== RXM
namespace rxm
{
constexpr Point kMix { 173, 213 }, kCutoff { 312, 123 }, kReso { 312, 302 }, kInt { 372, 213 }, kVelo { 507, 77 }, kVol { 515, 213 }, kDecay { 444, 284 }, kVolVelo { 508, 349 }, kDrive { 609, 213 }, kGlide { 78, 308 };
constexpr float kCells[] { -53.3f, -67.8f, -82.3f, -97.0f };

std::vector<FaceSpot> arrange()
{
    Builder b { Synth::RxM };
    b.knob ("Mix", kMix.x, kMix.y, 45, "Mix");
    b.knob ("Cutoff", kCutoff.x, kCutoff.y, 44);
    b.knob ("Resonance", kReso.x, kReso.y, 44);
    b.knob ("Filter Int", kInt.x, kInt.y, 33, "Int");
    b.knob ("Filter Decay", 444, 142, 33, "Decay");
    b.knob ("Filter Velo", kVelo.x, kVelo.y, 33, "Velo");
    b.knob ("Volume", kVol.x, kVol.y, 33, "Vol");
    b.knob ("Volume Decay", kDecay.x, kDecay.y, 33, "Decay");
    b.knob ("Volume Velo", kVolVelo.x, kVolVelo.y, 33, "Velo");
    b.knob ("Overdrive", kDrive.x, kDrive.y, 33, "Overdrive");
    b.knob ("Glide", kGlide.x, kGlide.y, 32, "Glide");
    b.knob ("Bend Up", 392, 451, 14, "Bend Up");
    b.knob ("Bend Down", 520, 451, 14, "Bend Down");
    b.knob ("Tune", 630, 451, 14, "Tune");
    auto& octave = b.put (Kind::List, "Octave", {});
    for (int i = 0; i < 3; ++i)                             // na ordem dos valores: 32, 16 e 8
    {
        const float from = kCells[3 - i], to = kCells[2 - i];
        FaceSpot::Key key;
        curve (key.shape, kMix, 163, from, to);
        curve (key.shape, kMix, 123, to, from, false);
        key.shape.closeSubPath();
        key.centre = polar (kMix, 143, 0.5f * (from + to));
        octave.area = octave.area.isEmpty() ? key.shape.getBounds() : octave.area.getUnion (key.shape.getBounds());
        octave.keys.push_back (std::move (key));
    }
    return std::move (b.list);
}

void still (Graphics& g, const std::vector<FaceSpot>& list)
{
    const float k = Pixels (g).k;
    const Grain rough (k, { { 46, 46, 1.0f }, { 100, 100, 0.55f }, { 210, 210, 0.25f } }, true, 5), steel (k, { { 5, 420, 0.7f }, { 3, 130, 0.5f }, { 2, 40, 0.3f } }, false, 6);
    const std::vector<std::pair<float, Colour>> tones { { 0.0f, pick (0xffc6c6c9, 0xff4a4d57) }, { 0.23f, pick (0xffa8a8ad, 0xff3c3f48) }, { 0.43f, pick (0xff87878c, 0xff30333a) },
                                                        { 0.60f, pick (0xff6a6a71, 0xff26282e) }, { 0.78f, pick (0xff525259, 0xff1c1e23) }, { 1.0f, pick (0xff3e3e47, 0xff131418) } };
    const Surface plaster { { 0, 0 }, { 705, 436 }, tones, &rough, 0.09f }, brushed { { 0, 0 }, { 705, 436 }, tones, &steel, 0.03f };
    plate (g, rounded ({ -9, -9, kWidth + 18, kFloor + 18 }, 1), plaster);

    // a chapa lisa do meio, com o bico do Overdrive
    Outline middle (round (kMix, 112));
    middle.add (round (kCutoff, 55)).add (round (kReso, 55));
    Path body;
    body.startNewSubPath (252, 134); body.lineTo (258, 126); body.lineTo (470, 126); body.lineTo (515, 137);
    body.cubicTo (590, 148, 650, 170, 690, 213); body.cubicTo (650, 262, 590, 278, 516, 290); body.lineTo (470, 301); body.lineTo (260, 301); body.lineTo (252, 291);
    body.closeSubPath();
    middle.add (body);
    plate (g, middle, brushed);

    // os riscos em volta dela
    auto lines = middle.border();
    curve (lines, kMix, 163, -109, 37.8f); curve (lines, kMix, 123, -100.4f, 43.6f); curve (lines, kMix, 123, 136.4f, 189.4f); curve (lines, kMix, 163, 141.8f, 199.3f);
    curve (lines, kCutoff, 85, -48.4f, 90); curve (lines, kReso, 85, 90, 227.5f);
    for (float a : kCells) line (lines, polar (kMix, 123, a), polar (kMix, 163, a));
    lines.startNewSubPath (394, 94); curve (lines, kVelo, 70, -45, 135, false); lines.lineTo (543, 141);
    lines.startNewSubPath (396, 336); curve (lines, kVolVelo, 70, 225, 45, false); lines.lineTo (543, 285);
    lines.startNewSubPath (62, 226); curve (lines, kGlide, 70, -45, -225, false); lines.lineTo (160, 325);
    line (lines, { 313, 0 }, { 313, 38 }); line (lines, { 313, 387 }, { 313, 427 });
    line (lines, { 578, 78 }, { 700, 78 }); line (lines, { 610, 78 }, { 610, 157 }); line (lines, { 690, 213 }, { 700, 213 }); line (lines, { 610, 270 }, { 610, 349 }); line (lines, { 578, 349 }, { 700, 349 });
    line (lines, { 0, 386 }, { 28, 358 }); line (lines, { 0, 427 }, { 700, 427 });
    engrave (g, lines);

    // o Glide, o anel e o funil do Mix, as capsulas do filtro e do volume
    const Cast drop { 0.35f, 4.0f, { 1.6f, 2.0f } };
    auto raised = [&] (const Outline& o, float width) { engrave (g, o.border(), 1.2f, 0.5f, 0.8f); plate (g, o, brushed, { width, shine(), 0.9f }); };
    raised (Outline (capsule (kGlide, polar (kMix, 60, 225), 48)), 6.0f);
    plate (g, round (kMix, 98), brushed, { 18.5f, shine(), 0.66f }, drop);
    plate (g, round (kMix, 80), { { 110, 150 }, { 236, 276 }, { { 0.0f, pick (0xff97979d, 0xff30333a) }, { 1.0f, pick (0xffa9a9ad, 0xff3c3f48) } }, &steel, 0.02f }, { 56.0f, shine(), 0.62f, true, true });
    raised (Outline (capsule (kInt, kVelo, 48)), 6.0f);
    raised (Outline (capsule (kVol, 52, kDecay, 51)).add (capsule (kDecay, 51, kVolVelo, 48)), 7.0f);

    const KnobLook metal { pick (0xffa5a5a9, 0xff5b5e67), pick (0xff808086, 0xff3a3c44), pick (0xff8d8d93, 0xff4a4d55), 0.20f };
    const Colour dim = pick (0xff26262d, 0xffc9ccd6), glow = pick (0x38ffffff, 0x80000000), title = pick (0xffecedf0, 0xffeef0f5), shade = pick (0x60000000, 0x90000000);
    const std::pair<Point, bool> captions[] { { { 0, -52 }, false }, { {}, false }, { {}, false }, { { 41, -17 }, true }, { { 1, -41 }, true }, { { -4, 42 }, true }, { { -5, 41 }, true }, { { 1, 42 }, true }, { { 1, -41 }, true }, { { 0, -40 }, true }, { { 0, -40 }, true } };
    for (size_t i = 0; i < list.size(); ++i)
    {
        const auto& s = list[i];
        if (s.kind != Kind::Knob) continue;
        knob (g, s.centre, s.radius, metal);
        if (i >= std::size (captions)) { label (g, s.caption, { s.centre.x - 21.0f, s.centre.y }, 7.6f, title, Face::Label, shade, Align::Right); continue; }
        if (i > 0) dots (g, s.centre, s.radius > 40.0f ? 36.0f : 27.0f, dim, pick (0xff17171c, 0xffc9ccd6));
        if (s.caption.isNotEmpty()) label (g, s.caption, s.centre + captions[i].first, 10.5f, dim, Face::Label, glow);
    }
    g.setColour (pick (0xffffffff, 0xffe8eaf0));            // o Int comeca do zero: o ponto do minimo e branco
    g.fillEllipse (Rect (6, 6).withCentre (kInt.translated (-27, 27)));

    for (auto [s, at, angle] : { std::tuple { "Cutoff", Point (313, 58), 0.0f }, { "Resonance", Point (313, 365), 0.0f }, { "Filter", Point (418, 87), -45.0f }, { "Volume", Point (419, 344), 45.0f }, { "RXM", Point (40, 451), 0.0f } })
    {
        slanted (g, s, at.translated (0.9f, 1.0f), at.y > 430.0f ? 15.0f : 11.5f, shade, Face::Heavy, angle);
        slanted (g, s, at, at.y > 430.0f ? 15.0f : 11.5f, title, Face::Heavy, angle);
    }
    // a serra e a quadrada, nas pontas do Mix
    Path saw, square;
    saw.startNewSubPath (108, 253); for (float x : { 120.0f, 132.0f }) { saw.lineTo (x - 12.0f, 242); saw.lineTo (x, 253); } saw.lineTo (132, 242);
    square.startNewSubPath (211, 253); square.lineTo (211, 243); square.lineTo (222.5f, 243); square.lineTo (222.5f, 253); square.lineTo (234, 253); square.lineTo (234, 243);
    for (const auto* p : { &saw, &square })
    {
        g.setColour (glow); g.strokePath (*p, juce::PathStrokeType (1.3f), AffineTransform::translation (0.8f, 0.9f));
        g.setColour (dim.withMultipliedAlpha (0.85f)); g.strokePath (*p, juce::PathStrokeType (1.3f));
    }
}

void moving (Graphics& g, const FaceSpot& s, float v)
{
    if (s.kind == Kind::List)
    {
        for (int i = 0; i < (int) s.keys.size(); ++i)
        {
            const auto& key = s.keys[(size_t) i];
            const bool on = i == s.keyOf (v);
            if (on) sink (g, key.shape, 9.0f, 0.30f);
            label (g, utf8 (s.control->choices[(size_t) i]), key.centre, 11.0f, pick (0xff3a3a42, on ? 0xffeef0f5 : 0xffaeb2bd), Face::Label, pick (0x40ffffff, 0x80000000));
        }
    }
    if (s.kind == Kind::Knob) led (g, polar (s.centre, s.radius > 40.0f ? 0.64f * s.radius : 0.53f * s.radius, s.angle (placeOf (*s.control, v))), s.radius > 20.0f ? 2.9f : 1.9f, Colour (0xffff1400));
}
}

// ==================================================================== RFM2
namespace rfm2
{
constexpr float kMid = 350.5f;
const Point kWheel { kMid, 225 };                       // o centro do volante
const Rect kUnison { 324, 13, 53, 17 };

std::vector<FaceSpot> arrange()
{
    Builder b { Synth::Rfm2 };
    b.put (Kind::Screen, "Transpose", { 189, 36, 40, 19 }, "Transpose");
    b.put (Kind::Screen, "Tune", { 159, 66, 40, 19 }, "Tune");
    b.put (Kind::Screen, "Voices", { 470, 36, 40, 19 }, "Voices");
    b.put (Kind::Screen, "Glide", { 500, 66, 40, 19 }, "Glide");
    b.put (Kind::Lamp, "Unison", kUnison, "Unison");
    b.knob ("Modulator Harmonic", 91, 158, 37, "Harmonic");
    b.knob ("Modulator Fine", 163, 173, 25, "Fine");
    b.knob ("Modulator Wave", 221, 180, 17, "Wave");
    b.knob ("Carrier Harmonic", 610, 158, 37, "Harmonic");
    b.knob ("Carrier Fine", 538, 173, 25, "Fine");
    b.put (Kind::Lamp, "Fixed Carrier", Rect (18, 18).withCentre ({ 474.5f, 185 }), "Fixed");
    b.knob ("Env to Pitch", 266, 117, 17.5f, "modulator pitch");
    b.knob ("Env to FM", 435, 117, 17.5f, "fm depth");
    const char* stages[] { "Attack", "Decay", "Sustain", "Release" };
    for (int i = 0; i < 4; ++i)
    {
        b.slider (("Mod " + String (stages[i])).toRawUTF8(), 317.5f + 21.7f * (float) i, 127, 73, String (stages[i]).substring (0, 1));
        b.slider (("Vol " + String (stages[i])).toRawUTF8(), 418.0f + 21.7f * (float) i, 307, 257, String (stages[i]).substring (0, 1));
    }
    b.knob ("FM Intensity", kMid, 214, 41, "FM");
    b.knob ("Vib/FM", kMid, 314, 17.5f);
    b.knob ("LFO Rate", kMid, 355, 17.5f, "Rate");
    b.knob ("Sub Osc Level", 176, 286, 17.5f, "sub osc level");
    b.knob ("Stereo Detune", 234, 368, 17.5f, "stereo detune");
    b.knob ("Main Level", 525, 286, 17.5f, "main level");
    b.knob ("Velocity", 467, 368, 17.5f, "velocity");
    b.put (Kind::Screen, "Bend Range", { 250, 445, 34, 16 }, "Bend Range");
    b.knob ("Wheel FM", 406, 453, 12, "Wheel FM");
    b.knob ("Wheel Vibrato", 560, 453, 12, "Wheel Vibrato");
    FaceSpot dice { Kind::Random };
    dice.area = { 600, 392, 74, 22 };
    dice.caption = "Randomize";
    b.list.push_back (dice);
    return std::move (b.list);
}

void still (Graphics& g, const std::vector<FaceSpot>& list)
{
    const float k = Pixels (g).k;
    const Grain steel (k, { { 4, 420, 0.7f }, { 3, 150, 0.6f }, { 2, 46, 0.5f } }, false, 6), leather (k, { { 100, 100, 1.0f }, { 210, 210, 0.45f } }, true, 11), sand (k, { { 190, 190, 1.0f }, { 380, 380, 0.5f } }, true, 12);
    using Tones = std::vector<std::pair<float, Colour>>;
    const Surface metal { { 0, 0 }, { 64, 490 }, Tones { { 0.0f, pick (0xffcfc7b6, 0xff4b453b) }, { 0.24f, pick (0xffbfb19c, 0xff433c32) }, { 0.41f, pick (0xffac9b83, 0xff3b342b) }, { 0.54f, pick (0xff978870, 0xff332d25) },
                                                         { 0.66f, pick (0xff837460, 0xff2b2620) }, { 0.82f, pick (0xff675c4d, 0xff211e19) }, { 1.0f, pick (0xff4a4139, 0xff171512) } }, &steel, 0.075f };
    const Surface beige { { kMid, 30 }, { kMid, 396 }, Tones { { 0.0f, pick (0xffdbd3c4, 0xff565047) }, { 0.38f, pick (0xffcdc1ac, 0xff4a4339) }, { 0.70f, pick (0xffa8987f, 0xff3a342b) }, { 1.0f, pick (0xff86775f, 0xff2d2821) } }, &steel, 0.03f };
    const Surface hide { { 0, 235 }, { 20, 430 }, Tones { { 0.0f, pick (0xffc4b89a, 0xff3f3c2c) }, { 0.5f, pick (0xff938b6c, 0xff2d2c20) }, { 1.0f, pick (0xff5f5c46, 0xff1c1c14) } }, &leather, 0.13f };
    const Surface core { { 0, 225 }, { 30, 410 }, Tones { { 0.0f, pick (0xffaf9f86, 0xff3b342b) }, { 0.42f, pick (0xff887961, 0xff2c2720) }, { 1.0f, pick (0xff4f483d, 0xff1a1815) } }, &steel, 0.055f };
    plate (g, rounded ({ -9, -9, kWidth + 18, kFloor + 18 }, 1), metal);

    const Rect frame { 13, 13, 674, 415 };
    auto below = [&] (float y, float to, auto&& draw) { const Graphics::ScopedSaveState state (g); g.reduceClipRegion (Rect (0, y, kWidth, to - y).getSmallestIntegerContainer()); draw(); };
    below (222, frame.getBottom(), [&]                       // o couro e, sobre ele, a chapa do meio com os quatro botoes
    {
        plate (g, round (kWheel, 269.5f), hide, { 1.0f, 0.3f, 0.5f, false, true }, { 0.55f, 6.0f, { 2.5f, 2.0f } });
        g.setColour (pick (0xfff0eee2, 0xff8d8772)); g.drawEllipse (Rect (539, 539).withCentre (kWheel), 1.1f);
        Outline middle (round (kWheel, 184));
        for (Point p : { Point (176, 286), Point (234, 368), Point (525, 286), Point (467, 368) }) middle.add (round (p, 41));
        plate (g, middle, core, { 7.0f, 0.85f * shine(), 0.88f }, { 0.5f, 4.0f, { 1.8f, 2.6f } });
    });
    Path dome;
    curve (dome, kWheel, 176.5f, -77, 77);
    dome.lineTo (414, 188); dome.lineTo (287, 188);
    dome.closeSubPath();
    Path stem;
    stem.startNewSubPath (286, 180);
    stem.lineTo (308, 356);
    curve (stem, { kMid, 351 }, 43, -97, -263, false);
    stem.lineTo (415, 180);
    stem.closeSubPath();
    plate (g, Outline (dome).add (stem), beige, { 4.0f, 0.35f * shine(), 0.86f }, { 0.55f, 4.0f, { 0.8f, 2.4f } });
    below (0, 222, [&]                                       // o aro de fora e o de dentro, escavados: escuros por fora, claros por dentro
    {
        const Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (rounded (frame.reduced (0.5f), 9));
        auto gutter = [&] (float outer, float inner, const Tones& tones)
        {
            juce::ColourGradient tone (tones.front().second, kWheel.x, kWheel.y, tones.back().second, kWheel.x, kWheel.y - outer, true);
            for (const auto& [at, colour] : tones) tone.addColour ((inner + (outer - inner) * at) / outer, colour);
            g.setGradientFill (tone);
            g.fillPath (ring (kWheel, outer, inner));
        };
        gutter (270, 254, { { 0.0f, pick (0x00e6e2d6, 0x00000000) }, { 0.18f, pick (0xffd9d7cb, 0xff57534a) }, { 0.45f, pick (0xffa9a89b, 0xff35322c) }, { 0.80f, pick (0xff56544b, 0xff191713) }, { 1.0f, pick (0xff34322c, 0xff0d0c0a) } });
        gutter (196, 172, { { 0.0f, pick (0x00ffffff, 0x00000000) }, { 0.14f, pick (0xfffdfdfb, 0xff8b8577) }, { 0.40f, pick (0xfff3f2ee, 0xff6d685d) }, { 0.60f, pick (0xffa3a297, 0xff35322c) }, { 0.86f, pick (0xff4c4a43, 0xff161411) }, { 1.0f, pick (0xff2f2d28, 0xff0b0a08) } });
    });

    Path lines;
    lines.addRoundedRectangle (frame, 10);
    line (lines, { 240, 145 }, { 461, 145 });
    line (lines, { kUnison.getX(), 13 }, { kUnison.getX(), 29.5f }); line (lines, { kUnison.getRight(), 13 }, { kUnison.getRight(), 29.5f });
    curve (lines, { kMid, 321 }, 50, -71, 71);
    lines.addRoundedRectangle (Rect (13, 435, 674, 35), 8);
    engrave (g, lines, 1.0f, 0.55f * shine() + 0.1f, 0.42f);
    for (Point p : { Point (176, 286), Point (234, 368), Point (525, 286), Point (467, 368) }) engrave (g, round (p, 32.5f), 1.0f, 0.45f, 0.45f);

    for (float side : { -1.0f, 1.0f })                       // as duas capsulas: um tubo de metal em volta de uma chapa aspera
    {
        const Point big (kMid + side * 255.5f, 153.5f), small (kMid + side * 99.5f, 194);
        auto hull = [&] (float in, float inSmall) { return capsule (big, 72.0f - in, small, 38.0f - inSmall); };
        engrave (g, hull (0, 0), 1.6f, 0.0f, 0.9f);
        plate (g, hull (0, 0), { {}, { 1, 1 }, Tones { { 0.0f, pick (0xffa2a2a2, 0xff48484b) } } }, { 12.5f, 0.62f * shine(), 1.45f, true }, { 0.6f, 6.0f, { 3.0f, 3.6f } });
        plate (g, hull (12.0f, 7.5f), { {}, { 1, 1 }, Tones { { 0.0f, pick (0xff6a6a6a, 0xff232326) } } });
        plate (g, hull (12.9f, 8.3f), { big.translated (-40, -64), big.translated (28, 70), Tones { { 0.0f, pick (0xffffffff, 0xffa8a8ac) }, { 0.45f, pick (0xffececec, 0xff828286) }, { 1.0f, pick (0xff949494, 0xff4c4c50) } } });
        plate (g, hull (17.4f, 11.8f), { { 0, 90 }, { 0, 225 }, Tones { { 0.0f, pick (0xff74746d, 0xff2b2b29) }, { 1.0f, pick (0xff52514b, 0xff1c1c1b) } }, &sand, 0.07f }, { 1.2f, 0.2f, 0.6f, false, true }, { 0.5f, 6.0f, { 2.0f, 2.8f } });
    }
    engrave (g, round ({ kMid, 214 }, 53), 2.4f, 0.75f * shine(), 0.15f);                      // o poco do FM
    plate (g, round ({ kMid, 214 }, 52), { {}, { 1, 1 }, Tones { { 0.0f, Colour (0xff25241f) } } }, { 9.0f, 0.12f, 0.8f, true, true });

    const Colour dark = pick (0xff3a362f, 0xffd8d2c4), light = pick (0xfffaf8f2, 0xfff4f1e8), low = pick (0xffe6dfd0, 0xff57524a), none {};
    const Colour onDark = pick (0x90000000, 0xa0000000), onBeige = pick (0x59ffffff, 0x80000000);
    const KnobLook silver { pick (0xff9c9ca1, 0xff5d5e66), pick (0xff828288, 0xff3b3c43), pick (0xff8a8a90, 0xff494b52), 0.215f };
    auto mark = [&] (const String& s, float x, float y, float cap, Colour c) { text (g, s, { x, y }, cap, c, Face::Book); };
    for (const auto& s : list)
    {
        const auto c = s.centre;
        const auto name = s.control != nullptr ? String (s.control->name) : String();
        if (s.kind == Kind::Screen)
        {
            const bool below = name == "Tune" || name == "Glide", strip = name == "Bend Range";
            screen (g, s.area, strip ? 4.0f : 5.5f, strip ? pick (0xff8d8069, 0xff57524a) : low);
            if (strip) label (g, s.caption, { s.area.getX() - 8.0f, s.area.getCentreY() }, 6.4f, light, Face::Book, onDark, Align::Right);
            else label (g, s.caption, { name == "Transpose" ? 240.0f : name == "Voices" ? 484.0f : name == "Tune" ? 177.0f : 522.0f, below ? 97.5f : 26.5f }, 7.4f, dark, Face::Book, onBeige);
            continue;
        }
        if (s.kind == Kind::Slider)
        {
            const bool volume = name.startsWith ("Vol");
            const Pixels px (g);
            const Rect slot = px (Rect (s.way.getCentreX() - 1.8f, s.way.getY() - 4.0f, 3.6f, s.way.getHeight() + 7.0f));
            g.setColour (Colour (0xff101010)); g.fillRect (slot);
            g.setColour (volume ? pick (0xffd9d4c8, 0xff6d675c) : pick (0x70ffffff, 0x40ffffff)); g.fillRect (slot.withX (slot.getRight()).withWidth (px.line (1.0f)));
            label (g, s.caption, { slot.getX() - 7.5f, 0.5f * (s.way.getY() + s.way.getBottom()) - 1.0f }, 8.0f, volume ? light.withMultipliedAlpha (0.85f) : dark, Face::Book, volume ? onDark : onBeige);
            const Colour dot = volume ? pick (0xfff0ede4, 0xffd8d2c4) : dark;
            g.setColour (dot); g.fillEllipse (Rect (5.2f, 5.2f).withCentre ({ slot.getRight() + 4.6f, s.way.getY() - 0.5f }));
            g.drawEllipse (Rect (4.0f, 4.0f).withCentre ({ slot.getRight() + 4.6f, s.way.getBottom() }), 1.1f);
            continue;
        }
        if (s.kind != Kind::Knob) continue;
        const float r = s.radius;
        if (r == 37.0f)                                      // Harmonic: o visor fica por tras do botao
        {
            const float side = c.x < kMid ? 1.0f : -1.0f;
            screen (g, side > 0.0f ? Rect (c.x + 10, 126, 45, 19) : Rect (c.x - 55, 126, 45, 19), 5.5f, pick (0xffd8d6d0, 0xff57524a));
            label (g, s.caption, { c.x + 1.0f, 114.5f }, 7.6f, light, Face::BookBold, onDark);
            for (float a : { -135.0f, 135.0f }) { g.setColour (pick (0xffe9e6dc, 0xffcac5b8)); g.drawLine ({ polar (c, 43.0f, a), polar (c, 48.5f, a) }, 1.4f); }
        }
        if (s.caption == "Fine") { label (g, s.caption, { c.x, 135 }, 7.6f, light, Face::BookBold, onDark); mark ("0", c.x, 144, 6.0f, light); mark ("-", c.x - 25, 192, 7.0f, light); mark ("+", c.x + 24, 192, 7.0f, light); }
        if (s.caption == "Wave")
        {
            for (int i = 0; i < 10; ++i) { const float a = -135.0f + 30.0f * (float) i; g.setColour (pick (0xffe9e6dc, 0xffcac5b8)); g.drawLine ({ polar (c, 21.0f, a), polar (c, 25.0f, a) }, 1.2f); }
            label (g, s.caption, { 258, 194 }, 7.4f, light.withMultipliedAlpha (0.92f), Face::Book, onDark);
        }
        if (r == 17.5f && c.y < 130) { around (g, s.caption, c, 30.5f, 7.2f, dark, Face::Book); mark ("0", c.x, c.y - 22.5f, 6.0f, dark); mark ("-", c.x - 21, c.y + 13, 7.0f, dark); mark ("+", c.x + 20, c.y + 13, 7.0f, dark); }
        if (c.y > 280 && c.y < 400 && std::fabs (c.x - kMid) > 20)
        {
            around (g, s.caption, c, 24.0f, 6.0f, light.withMultipliedAlpha (0.92f), Face::Book);
            dots (g, c, 19.0f, light, light);
        }
        if (name == "FM Intensity") dots (g, { kMid, 214 }, 43.5f, dark, pick (0xff26231e, 0xffd8d2c4));
        if (name == "Vib/FM") { mark ("0", kMid, 292.5f, 5.6f, dark); dots (g, c.translated (0, -7), 21.5f, none, pick (0xff26231e, 0xffd8d2c4)); g.fillEllipse (Rect (5.6f, 5.6f).withCentre ({ c.x - 21.5f, c.y + 14.5f })); mark ("Vib", 313, 320, 7.2f, dark); mark ("FM", 386, 320, 7.2f, dark); }
        if (name == "LFO Rate") { dots (g, c.translated (0, -7), 21.5f, dark, pick (0xff26231e, 0xffd8d2c4)); }
        if (r == 12.0f) label (g, s.caption, { c.x - 19.0f, c.y }, 6.4f, light, Face::Book, onDark, Align::Right);
        knob (g, c, r, silver);
    }
    label (g, "Modulation Env", { kMid, 60.5f }, 8.6f, dark, Face::Book, onBeige);
    label (g, "Volume Env", { 451, 242 }, 8.4f, light, Face::Book, onDark);
    for (auto [s, x, y, cap] : { std::tuple { "Modulator", 227.0f, 209.0f, 8.8f }, { "Carrier", 463.0f, 209.0f, 8.8f }, { "FM", kMid, 153.0f, 9.0f }, { "LFO", kMid, 281.0f, 8.4f }, { "Rate", kMid, 381.5f, 8.2f } }) label (g, s, { x, y }, cap, light, Face::BookBold, onDark);
    label (g, "Fixed", { 474.5f, 170 }, 7.6f, light, Face::BookBold, onDark);
    label (g, "RFM2", { 28, 453 }, 12.0f, light, Face::BookBold, onDark, Align::Left);
    label (g, "Randomize", { 647, 384 }, 7.0f, pick (0xffd6ccba, 0xffc9c2b2), Face::Book, onDark);
    screen (g, { 624, 394, 48, 18 }, 5.0f, pick (0xffb9ab92, 0xff57524a));
    plate (g, round ({ 609, 403 }, 7), { {}, { 1, 1 }, Tones { { 0.0f, pick (0xff9a9a9e, 0xff55565c) } } }, { 3.5f, shine(), 0.8f }, { 0.5f, 2.5f, { 1, 1.4f } });
    plate (g, round ({ 609, 403 }, 3.4f), { {}, { 1, 1 }, Tones { { 0.0f, pick (0xff77777c, 0xff3b3c42) } } }, { 2.0f, 0.5f, 0.6f, true, true });
}

void moving (Graphics& g, const FaceSpot& s, float v)
{
    const Colour red (0xffd02020), cyan (0xff3fdcd6);
    auto digits = [&] (const String& t, Point p, float room) { text (g, t, p, 7.6f, cyan, Face::Ui, Align::Centre, 0.0f, room); };
    switch (s.kind)
    {
        case Kind::Knob:
            if (s.radius == 37.0f) digits (utf8 (s.control->text (v)), { s.centre.x + (s.centre.x < kMid ? 44.0f : -44.0f), 135.5f }, 17.0f);
            led (g, polar (s.centre, s.radius * (s.radius > 30.0f ? 0.64f : s.radius > 20.0f ? 0.48f : 0.52f), s.angle (placeOf (*s.control, v))), s.radius > 20.0f ? 2.4f : s.radius > 13.0f ? 1.9f : 1.6f, red);
            break;
        case Kind::Slider:
        {
            const float y = s.way.getBottom() - s.way.getHeight() * placeOf (*s.control, v);
            g.setColour (Colour (0xffb0302c));
            g.fillRect (Pixels (g) (Rect::leftTopRightBottom (s.way.getCentreX() - 1.8f, y, s.way.getCentreX() + 1.8f, s.way.getBottom() + 3.0f)));
            thumb (g, { s.way.getCentreX(), y }, 9.3f, red);
            break;
        }
        case Kind::Screen: digits (utf8 (s.control->text (v)), s.area.getCentre(), s.area.getWidth() - 5.0f); break;
        case Kind::Random: digits (String (juce::roundToInt (100.0f * v)) + "%", { 648, 403 }, 40.0f); break;
        case Kind::Lamp:
            if (String (s.control->name) == "Unison")
            {
                if (v > 0.5f) sink (g, rounded (s.area.reduced (0.8f, 0.6f), 1.0f), 5.0f, 0.42f);
                label (g, s.caption, s.area.getCentre().translated (0, 0.5f), 7.4f, v > 0.5f ? Colour (0xfffffdf6) : pick (0xff3a362f, 0xffd8d2c4), Face::Book, v > 0.5f ? black (0.6f) : pick (0x59ffffff, 0x80000000));
                break;
            }
            g.setColour (v > 0.5f ? Colour (0xffd33a34) : Colour (0xff4a4541));
            g.fillEllipse (s.area);
            plate (g, round (s.area.getCentre(), 6.2f), { {}, { 1, 1 }, { { 0.0f, Colour (0xff8d8d92) } } }, { 2.6f, 0.9f, 0.8f });
            led (g, s.area.getCentre(), 1.9f, v > 0.5f ? red : Colour (0xff3a2424));
            break;
        default: break;
    }
}
}

// ==================================================================== RXP
namespace rxp
{
const Point kFrequency { 350, 90 }, kReso { 350, 319 };
constexpr float kCells = 165.0f, kCell = 25.0f;             // as teclas do Octave e do acompanhamento do teclado
const Rect kStrip { 8, 410, 686, 57 };

std::vector<FaceSpot> arrange()
{
    Builder b { Synth::RxP };
    auto& octave = b.put (Kind::List, "Octave", { 10, kCells, 43, 3 * kCell });
    for (int i = 0; i < 3; ++i) { const Rect r (10, kCells + kCell * (float) (2 - i), 43, kCell); octave.keys.push_back ({ rounded (r, 0.5f), r.getCentre() }); }          // 16, 8 e 4: de baixo para cima
    const char* waves[] { "Triangle", "Sawtooth", "Square", "-1 Octave", "-2 Octaves", "Noise" };
    for (int i = 0; i < 6; ++i) b.slider (waves[i], 73.0f + 27.8f * (float) i, 257, 149);
    b.knob ("Vib/Wah", 275, 157, 30);
    b.knob ("Speed", 275, 253, 30, "Speed");
    b.knob ("Cutoff", kFrequency.x, kFrequency.y, 43, "Frequency");
    b.knob ("Resonance", kReso.x, kReso.y, 43, "Resonance");
    auto& follow = b.put (Kind::List, "Key Follow", { 328, kCells, 44, 3 * kCell });
    follow.keys.push_back ({});                             // nenhuma acesa: o filtro nao acompanha o teclado
    for (int i = 0; i < 3; ++i) { const Rect r (328, kCells + kCell * (float) i, 44, kCell); follow.keys.push_back ({ rounded (r, 0.5f), r.getCentre() }); }
    b.knob ("Filter Int", 419, 154, 30, "ADSR Int");
    b.knob ("Filter Velo", 479, 80, 30, "Velo Filter");
    b.knob ("Volume", 419, 255, 30, "Volume");
    b.knob ("Volume Velo", 479, 327, 30, "Velo Volume");
    const char* stages[] { "Attack", "Decay", "Sustain", "Release" };
    for (int i = 0; i < 4; ++i) b.slider (stages[i], 504.0f + 27.8f * (float) i, 257, 149, String (stages[i]).substring (0, 1));
    b.knob ("Chorus", 643, 152, 30, "Chorus");
    b.knob ("Overdrive", 643, 253, 30, "Overdrive");
    auto& mode = b.put (Kind::List, "Amp Mode", { 210, 427, 88, 23 }, "Volume");
    for (int i = 0; i < 2; ++i) { const Rect r (210.0f + 44.0f * (float) i, 427, 44, 23); mode.keys.push_back ({ rounded (r, 0.5f), r.getCentre() }); }
    b.knob ("Bend Up", 412, 438.5f, 14, "Bend Up");
    b.knob ("Bend Down", 532, 438.5f, 14, "Bend Down");
    b.knob ("Tune", 634, 438.5f, 14, "Tune");
    return std::move (b.list);
}

void still (Graphics& g, const std::vector<FaceSpot>& list)
{
    const float k = Pixels (g).k;
    const Grain stone (k, { { 40, 40, 1.0f }, { 88, 88, 0.55f }, { 200, 200, 0.22f } }, true, 31), steel (k, { { 3, 58, 0.8f }, { 5, 150, 0.6f }, { 3, 380, 0.35f } }, false, 32);
    const std::vector<std::pair<float, Colour>> tones { { 0.0f, pick (0xffbccaca, 0xff4c555b) }, { 0.19f, pick (0xffa7b8b8, 0xff424b51) }, { 0.42f, pick (0xff859799, 0xff343c42) }, { 0.68f, pick (0xff64757b, 0xff262d33) }, { 0.93f, pick (0xff4a5762, 0xff1a2026) }, { 1.0f, pick (0xff414e5a, 0xff161b21) } };
    const Surface rough { { 0, 0 }, { 735, 262 }, tones, &stone, 0.07f }, brushed { { 0, 0 }, { 735, 262 }, tones, &steel, 0.05f };
    const float light = darkSkin() ? 0.30f : 0.66f;
    const Rim edge { 4.6f, light, 0.82f, false, false, 0.10f };
    const Cast drop { 0.30f, 6.0f, { 2.0f, 3.4f } };
    plate (g, rounded ({ -9, -9, kWidth + 18, kFloor + 18 }, 1), rough);

    Path body;                                              // o corpo, pontudo a esquerda
    body.startNewSubPath (8.5f, 268); body.lineTo (8.5f, 140); body.cubicTo (9, 96, 100, 60, 290, 53); body.lineTo (662, 53); body.quadraticTo (694, 53, 694, 85);
    body.lineTo (694, 320); body.quadraticTo (694, 352, 662, 352); body.lineTo (290, 352); body.cubicTo (120, 350, 9, 318, 8.5f, 268);
    body.closeSubPath();
    plate (g, body, brushed, edge, drop);
    plate (g, rounded (kStrip, 10), brushed, edge, drop);

    auto poly = [] (std::initializer_list<Point> points) { Path p; bool first = true; for (auto q : points) { if (first) p.startNewSubPath (q); else p.lineTo (q); first = false; } p.closeSubPath(); return p; };
    const Colour glow = pick (0xffe9f1f1, 0xff8b979d), navy (0xff060b18);
    g.setColour (glow.withMultipliedAlpha (0.8f));          // o degrau dos trilhos, que nasce na ponta esquerda
    g.fillPath (poly ({ { 15, 127 }, { 55, 118 }, { 257, 96 }, { 292, 96 }, { 292, 100 }, { 257, 100 }, { 55, 121 } }));
    g.setColour (navy.withAlpha (0.45f));
    g.fillPath (poly ({ { 15, 279 }, { 55, 287 }, { 257, 306 }, { 257, 311 }, { 55, 290 } }));

    Path field;                                             // a cava do ADSR: clara em cima, escura embaixo
    field.addRectangle (Rect (470, 95, 219, 216));
    plate (g, field, { { 0, 96 }, { 0, 311 }, { { 0.0f, pick (0xffa5b6b8, 0xff454f56) }, { 0.14f, pick (0xff8b9c9f, 0xff3a434a) }, { 0.32f, pick (0xff66767d, 0xff2b3239) }, { 0.60f, pick (0xff48545b, 0xff1d2328) }, { 0.85f, pick (0xff323b43, 0xff13171b) }, { 1.0f, pick (0xff212832, 0xff0b0e12) } }, &stone, 0.07f });

    Outline column (round (kFrequency, 70));
    column.add (round (kReso, 70)).add (rounded ({ 300, 90, 115, 229 }, 1));
    plate (g, column, brushed, { 12.5f, light, 0.82f, false, false, 0.12f }, drop);

    // chapas de canto cortado: cada face da borda tem um tom so
    auto facets = [&] (const std::vector<Point>& foot, const std::vector<Point>& top)
    {
        auto closed = [] (const std::vector<Point>& points) { Path p; p.startNewSubPath (points.front()); for (size_t i = 1; i < points.size(); ++i) p.lineTo (points[i]); p.closeSubPath(); return p; };
        plate (g, closed (foot), brushed, {}, drop);
        const size_t n = foot.size();
        for (size_t i = 0; i < n; ++i)
        {
            const size_t j = (i + 1) % n;
            const Point along = foot[j] - foot[i], out = Point (along.y, -along.x) / along.getDistanceFromOrigin();
            const float t = -0.7071f * (out.x + out.y);     // as pontas vao no sentido do relogio
            Path face;
            face.addQuadrilateral (foot[i].x, foot[i].y, foot[j].x, foot[j].y, top[j].x, top[j].y, top[i].x, top[i].y);
            g.setColour (t > 0.0f ? glow.withMultipliedAlpha (juce::jmin (1.0f, 1.45f * t * light)) : navy.withAlpha (juce::jmin (1.0f, -0.92f * t)));
            g.fillPath (face);
        }
        plate (g, closed (top), brushed);
    };
    facets ({ { 257, 96 }, { 292, 96 }, { 318, 131 }, { 318, 276 }, { 290, 311 }, { 257, 311 }, { 232, 277 }, { 232, 131 } },
            { { 260, 105.5f }, { 289, 105.5f }, { 313.5f, 133 }, { 313.5f, 274 }, { 288, 302 }, { 260, 302 }, { 236.5f, 275 }, { 236.5f, 133 } });
    facets ({ { 455, 19 }, { 501, 19 }, { 530, 58 }, { 530, 108 }, { 485, 154 }, { 485, 204.5f }, { 404, 204.5f }, { 380, 174 }, { 380, 131 } },
            { { 460, 38 }, { 495, 38 }, { 517, 66 }, { 517, 104 }, { 478, 149 }, { 478, 198.5f }, { 406, 198.5f }, { 384.5f, 172 }, { 384.5f, 133 } });
    facets ({ { 404, 204.5f }, { 485, 204.5f }, { 485, 256 }, { 530, 302 }, { 530, 350 }, { 501, 391 }, { 455, 391 }, { 380, 277 }, { 380, 234 } },
            { { 406, 209.5f }, { 479, 209.5f }, { 479, 257 }, { 517, 300 }, { 517, 344 }, { 495, 372 }, { 460, 372 }, { 384.5f, 275 }, { 384.5f, 236 } });
    facets ({ { 622, 96 }, { 662, 96 }, { 688, 126 }, { 688, 279 }, { 662, 311 }, { 625, 311 }, { 601, 279 }, { 601, 130 } },
            { { 626, 105.5f }, { 660, 105.5f }, { 682.5f, 130 }, { 682.5f, 276 }, { 660, 301.5f }, { 628, 301.5f }, { 604.5f, 276 }, { 604.5f, 132 } });

    const Colour white = pick (0xfff4f9f9, 0xffe6edf0), shade = pick (0x68000a14, 0x90000000), ink = pick (0xff20282e, 0xffb9c4ca);
    auto title = [&] (const String& s, float x, float y, Align align = Align::Centre) { label (g, s, { x, y }, 9.2f, white, Face::Label, shade, align); };
    const KnobLook grey { pick (0xffa8a7ac, 0xff5f6067), pick (0xff7c7c82, 0xff3a3b42), pick (0xff8a8a90, 0xff494b52), 0.19f };
    const float one = Pixels (g).line (1.4f);
    auto keys = [&] (const FaceSpot& s, bool open)          // teclas: um risco escuro em volta, luz nas bordas de baixo
    {
        const Rect r = s.area;
        Path lines;
        for (const auto& key : s.keys) if (! key.shape.isEmpty() && key.shape.getBounds().getY() > r.getY() + 1.0f) line (lines, key.shape.getBounds().getTopLeft(), key.shape.getBounds().getTopRight());
        for (const auto& key : s.keys) if (! key.shape.isEmpty() && key.shape.getBounds().getX() > r.getX() + 1.0f && key.shape.getBounds().getY() < r.getY() + 1.0f) line (lines, key.shape.getBounds().getTopLeft(), key.shape.getBounds().getBottomLeft());
        line (lines, r.getTopLeft(), r.getTopRight()); line (lines, r.getTopRight(), r.getBottomRight()); line (lines, r.getBottomRight(), r.getBottomLeft());
        if (! open) line (lines, r.getBottomLeft(), r.getTopLeft());
        engrave (g, lines, 1.4f, 0.8f * shine(), 0.7f);
    };
    int wave = 0;
    for (const auto& s : list)
    {
        if (s.kind == Kind::List)
        {
            if (s.area.getX() < 50.0f) { g.setColour (glow.withAlpha (darkSkin() ? 0.10f : 0.32f)); g.fillRect (s.area); }
            keys (s, s.area.getX() < 50.0f);
            if (s.caption.isNotEmpty()) label (g, s.caption, { s.area.getX() - 8.0f, s.area.getCentreY() }, 7.6f, white, Face::Label, shade, Align::Right);
        }
        if (s.kind == Kind::Slider)
        {
            const Pixels px (g);
            const float x = s.way.getCentreX();
            const Rect slot = px (Rect (x - 2.0f, 139, 4.0f, 127));
            g.setColour (Colour (0xff050608)); g.fillRect (slot);
            g.setColour (pick (0xc0ffffff, 0x50ffffff)); g.fillRect (slot.withX (slot.getRight()).withWidth (px.line (1.2f)));
            g.setColour (ink); g.fillEllipse (Rect (6, 6).withCentre ({ slot.getRight() + 6.4f, 142 })); g.drawEllipse (Rect (4.6f, 4.6f).withCentre ({ slot.getRight() + 6.4f, 263 }), 1.2f);
            if (s.caption.isNotEmpty()) { title (s.caption, x - 13.0f, 203); continue; }
            Path p;                                         // a onda de cada trilho
            const float y = 279;
            if (wave == 0) { p.startNewSubPath (x - 8, y + 4); p.lineTo (x - 3, y - 5); p.lineTo (x + 3, y + 4); p.lineTo (x + 8, y - 5); }
            if (wave == 1) { p.startNewSubPath (x - 5, y + 5); p.lineTo (x - 5, y - 5); p.lineTo (x + 5, y + 5); p.lineTo (x + 5, y - 5); }
            if (wave >= 2 && wave <= 4) { const float w = wave == 2 ? 7.0f : 5.0f, c = wave == 2 ? x : x - 5.0f; p.startNewSubPath (c - w, y + 5); p.lineTo (c - w, y - 5); p.lineTo (c, y - 5); p.lineTo (c, y + 5); p.lineTo (c + w, y + 5); p.lineTo (c + w, y - 5); }
            if (wave == 3 || wave == 4) label (g, wave == 3 ? "-1" : "-2", { x + 7.5f, y }, 8.0f, white, Face::Label, shade);
            if (wave == 5) title ("Noise", x, y);
            g.setColour (shade); g.strokePath (p, juce::PathStrokeType (one), AffineTransform::translation (0.9f, 0.9f));
            g.setColour (white); g.strokePath (p, juce::PathStrokeType (one));
            ++wave;
        }
        if (s.kind != Kind::Knob) continue;
        const auto c = s.centre;
        const float r = s.radius;
        const auto name = String (s.control->name);
        const bool centred = name == "Vib/Wah" || name == "Filter Int";
        if (r < 20.0f) label (g, s.caption, { c.x - 21.0f, c.y }, 7.6f, white, Face::Label, shade, Align::Right);
        else dots (g, c, 0.80f * r + (r > 40.0f ? 0.0f : 1.0f), centred ? Colour() : ink, ink);
        if (centred)                                        // o zero fica no alto, marcado por uma chapinha
        {
            g.setColour (white); g.fillEllipse (Rect (6, 6).withCentre (c.translated (-25, 25)));
            const Rect box = Rect (12, 12).withCentre ({ c.x, c.y - 42 });
            plate (g, rounded (box, 1.0f), brushed, { 1.4f, 0.5f * shine(), 0.7f }, { 0.4f, 2.0f, { 0.8f, 1.0f } });
            g.setColour (white); g.drawEllipse (Rect (4.8f, 4.8f).withCentre (box.getCentre()), 1.6f);
        }
        knob (g, c, r, grey);
    }
    title ("Vib", 251, 195); title ("Wah", 298, 195); title ("Speed", 275, 212); title ("Frequency", 350, 147); title ("Resonance", 350, 262);
    title ("Velo Filter", 473, 119); title ("ADSR Int", 477, 190, Align::Right); title ("Volume", 477, 219, Align::Right); title ("Velo Volume", 474, 288); title ("Chorus", 643, 193); title ("Overdrive", 643, 211);
    slanted (g, "RXP", { 77, 38 }, 21.0f, shade, Face::Heavy, 0.0f, 0.0f);
    slanted (g, "RXP", { 76, 37 }, 21.0f, white, Face::Heavy, 0.0f, 0.0f);
}

void moving (Graphics& g, const FaceSpot& s, float v)
{
    const Colour orange (0xfff8981d);
    if (s.kind == Kind::Slider) thumb (g, { s.way.getCentreX(), s.way.getBottom() - s.way.getHeight() * placeOf (*s.control, v) }, 9.6f, orange);
    if (s.kind == Kind::Knob) led (g, polar (s.centre, s.radius * (s.radius > 40.0f ? 0.64f : 0.55f), s.angle (placeOf (*s.control, v))), s.radius > 20.0f ? 3.0f : 1.9f, orange);
    const bool follow = String (s.control->name) == "Key Follow";
    for (int i = 0; i < (int) s.keys.size(); ++i)
    {
        const auto& key = s.keys[(size_t) i];
        if (key.shape.isEmpty()) continue;
        const bool on = i == s.keyOf (v);
        if (on) sink (g, key.shape, 7.0f, 0.32f);
        label (g, follow ? String (i) + "/3" : utf8 (s.control->choices[(size_t) i]), key.centre, 9.2f, pick (0xfff4f9f9, on ? 0xffffffff : 0xffc3cdd2), Face::Label, pick (0x68000a14, 0x90000000));
    }
}
}

// ==================================================================== RXE
namespace rxe
{
const Point kWave { 153, 91 }, kVib { 153, 198 }, kSpeed { 152, 326 }, kCutoff { 287, 121 }, kReso { 287, 285 }, kInt { 358, 194 }, kVeloFilter { 402, 326 }, kVolume { 571, 200 }, kVeloVolume { 529, 326 };
constexpr float kTabs = 153.0f, kTab = 94.0f / 3.0f;        // as teclas do Octave e do Chorus, tres de cada lado
constexpr float kLeftTab = 33.0f, kRightTab = 639.0f;

Path tab (int i, bool left)                                 // a primeira e a ultima tem o canto de dentro arredondado
{
    Path p;
    const float y = kTabs + kTab * (float) i;
    if (left) p.addRoundedRectangle (-9, y, kLeftTab + 9, kTab, 6, 6, false, i == 0, false, i == 2);
    else p.addRoundedRectangle (kRightTab, y, kWidth - kRightTab + 9, kTab, 6, 6, i == 0, false, i == 2, false);
    return p;
}

std::vector<FaceSpot> arrange()
{
    Builder b { Synth::RxE };
    b.knob ("Wave", kWave.x, kWave.y, 45, "Wave");
    b.knob ("Vib/PWM", kVib.x, kVib.y, 32, "Vib/PWM");
    b.knob ("Speed", kSpeed.x, kSpeed.y, 32, "Speed");
    b.knob ("Cutoff", kCutoff.x, kCutoff.y, 46, "Cutoff");
    b.knob ("Resonance", kReso.x, kReso.y, 46, "Resonance");
    b.knob ("AR Int", kInt.x, kInt.y, 32, "AR Int");
    b.knob ("Velo Filter", kVeloFilter.x, kVeloFilter.y, 32, "Velo Filter");
    b.slider ("Attack", 442, 279, 129, "Attack");
    b.slider ("Release", 477.5f, 279, 129, "Release");
    b.knob ("Volume", kVolume.x, kVolume.y, 44, "Volume");
    b.knob ("Velo Volume", kVeloVolume.x, kVeloVolume.y, 32, "Velo Volume");
    auto& octave = b.put (Kind::List, "Octave", { 0, kTabs, kLeftTab, 3 * kTab });
    for (int i = 0; i < 3; ++i) octave.keys.push_back ({ tab (2 - i, true), { 21, kTabs + kTab * (2.5f - (float) i) } });          // 16, 8 e 4: de baixo para cima
    auto& chorus = b.put (Kind::List, "Chorus", { kRightTab, kTabs, kWidth - kRightTab, 3 * kTab });
    chorus.keys.push_back ({});                             // desligado: nenhuma tecla afundada
    for (int i = 0; i < 3; ++i) chorus.keys.push_back ({ tab (i, false), { 644, kTabs + kTab * (0.5f + (float) i) } });
    b.knob ("Bend Up", 392, 438, 14, "Bend Up");
    b.knob ("Bend Down", 520, 438, 14, "Bend Down");
    b.knob ("Tune", 630, 438, 14, "Tune");
    return std::move (b.list);
}

void still (Graphics& g, const std::vector<FaceSpot>& list)
{
    const float k = Pixels (g).k;
    const Grain steel (k, { { 5, 420, 0.8f }, { 3, 150, 0.6f }, { 2, 46, 0.4f } }, false, 21), rough (k, { { 60, 60, 1.0f }, { 128, 128, 0.7f }, { 250, 250, 0.35f } }, true, 22);
    const std::vector<std::pair<float, Colour>> tones { { 0.0f, pick (0xffaba6a0, 0xff494643) }, { 0.30f, pick (0xff99928a, 0xff3d3a37) }, { 0.52f, pick (0xff877f76, 0xff322f2c) }, { 0.75f, pick (0xff736b62, 0xff272422) }, { 1.0f, pick (0xff5c554d, 0xff1a1817) } };
    const Surface brushed { { 0, 20 }, { 700, 190 }, tones, &steel, 0.06f }, cast { { 0, 60 }, { 700, 150 }, tones, &rough, 0.09f };
    plate (g, rounded ({ -9, -9, kWidth + 18, kFloor + 18 }, 1), brushed);

    // a faixa aspera em volta dos botoes, um degrau entre a chapa do fundo e a de dentro, e o campo do Attack e do Release
    auto oval = [] (float w, float h) { Path p; p.addEllipse (Rect (2 * w, 2 * h).withCentre ({ 154, 206 })); return p; };
    Path field;
    field.startNewSubPath (330, 98); field.lineTo (505, 98); field.cubicTo (532, 99, 546, 116, 556, 147); field.lineTo (600, 190); field.lineTo (530, 308); field.lineTo (330, 308);
    field.closeSubPath();
    const auto between = rounded ({ 230, 121, 118, 164 }, 1);
    Outline outside (round (kWave, 75)), inside (round (kWave, 56));
    outside.add (between);
    inside.add (between);
    outside.add (oval (113, 141)).add (round (kSpeed, 60)).add (round (kCutoff, 81)).add (round (kReso, 81)).add (round (kVeloFilter, 60)).add (capsule (kVolume, 57, kVeloVolume, 60)).flush (field);
    inside.add (oval (94, 122)).add (round (kSpeed, 41)).add (round (kCutoff, 62)).add (round (kReso, 62)).add (capsule ({ 357, 180 }, 43, kVeloFilter, 41));
    const Outline volume (capsule (kVolume, 40, kVeloVolume, 41));
    plate (g, outside, cast, { 19.0f, 0.42f * shine(), 0.52f });
    plate (g, inside, brushed);
    plate (g, volume, brushed);

    Path lines = outside.border();
    lines.addPath (inside.border());
    lines.addPath (volume.border());
    line (lines, { 366, 98 }, { 505, 98 }); lines.cubicTo (532, 99, 542, 112, 552, 140);
    line (lines, { 462.5f, 308 }, { 470.5f, 308 });
    auto frame = [&] (float in, float corner, float tabIn, float tabCorner)                    // a moldura contorna as teclas dos dois lados
    {
        const float l = 7 + in, r = 693 - in, t = 7 + in, b = 399 - in, up = kTabs - tabIn, low = kTabs + 3 * kTab + tabIn, left = kLeftTab + tabIn, right = kRightTab - tabIn;
        lines.startNewSubPath (l, up); lines.lineTo (l, t + corner); lines.quadraticTo (l, t, l + corner, t); lines.lineTo (r - corner, t); lines.quadraticTo (r, t, r, t + corner); lines.lineTo (r, up);
        lines.startNewSubPath (r, low); lines.lineTo (r, b - corner); lines.quadraticTo (r, b, r - corner, b); lines.lineTo (l + corner, b); lines.quadraticTo (l, b, l, b - corner); lines.lineTo (l, low);
        const float from = tabIn > 0.0f ? l : -4.0f, to = tabIn > 0.0f ? r : kWidth + 4.0f;
        lines.startNewSubPath (from, up); lines.lineTo (left - tabCorner, up); lines.quadraticTo (left, up, left, up + tabCorner); lines.lineTo (left, low - tabCorner); lines.quadraticTo (left, low, left - tabCorner, low); lines.lineTo (from, low);
        lines.startNewSubPath (to, up); lines.lineTo (right + tabCorner, up); lines.quadraticTo (right, up, right, up + tabCorner); lines.lineTo (right, low - tabCorner); lines.quadraticTo (right, low, right + tabCorner, low); lines.lineTo (to, low);
    };
    frame (0, 22, 0, 6);
    frame (8.5f, 14, 8.5f, 12);
    line (lines, { 7, kTabs }, { 15.5f, kTabs - 8.5f }); line (lines, { 684.5f, kTabs + 3 * kTab + 8.5f }, { 693, kTabs + 3 * kTab });
    for (float y : { kTabs + kTab, kTabs + 2 * kTab }) { line (lines, { -4, y }, { kLeftTab + 8.5f, y }); line (lines, { kRightTab - 8.5f, y }, { kWidth + 4, y }); }
    lines.addRoundedRectangle (Rect (7, 408, 686, 59), 14);
    curve (lines, kWave, 50, -90, 135);
    engrave (g, lines, 1.7f, 0.72f * shine(), 0.72f);

    const Colour light = pick (0xfff1eee9, 0xffece8e2), shade = pick (0x70000000, 0x90000000), dim = pick (0xff3a3633, 0xffcac4bb), full = pick (0xff2b2826, 0xffcac4bb);
    auto title = [&] (const String& s, float x, float y, Align align = Align::Centre) { label (g, s, { x, y }, 9.2f, light, Face::Label, shade, align); };
    const KnobLook silver { pick (0xffa9a9ac, 0xff5e5f66), pick (0xff83838a, 0xff3b3c43), pick (0xff8a8a90, 0xff494b52), 0.20f };
    for (const auto& s : list)
    {
        if (s.kind == Kind::Slider)
        {
            const Pixels px (g);
            const Rect slot = px (Rect (s.way.getCentreX() - 1.9f, s.way.getY() - 8.0f, 3.8f, s.way.getHeight() + 16.0f));
            g.setColour (Colour (0xff0c0b0a)); g.fillRect (slot);
            g.setColour (pick (0x80ffffff, 0x40ffffff)); g.fillRect (slot.withX (slot.getRight()).withWidth (px.line (1.0f)));
            g.setColour (full); g.fillEllipse (Rect (5.6f, 5.6f).withCentre ({ slot.getRight() + 7.0f, slot.getY() + 3.5f }));
            g.setColour (dim); g.drawEllipse (Rect (4.4f, 4.4f).withCentre ({ slot.getRight() + 7.0f, slot.getBottom() - 3.5f }), 1.2f);
            const bool left = s.caption == "Attack";
            title (s.caption, left ? slot.getX() - 7.0f : slot.getRight() + 9.0f, 154, left ? Align::Right : Align::Left);
        }
        if (s.kind != Kind::Knob) continue;
        const auto c = s.centre;
        const float r = s.radius;
        if (r < 20.0f) label (g, s.caption, { c.x - 21.0f, c.y }, 7.6f, light, Face::Label, shade, Align::Right);
        else if (s.caption != "Wave") dots (g, c, 0.82f * r + 1.0f, s.caption == "AR Int" ? Colour() : dim, full);
        if (s.caption == "AR Int")                           // comeca do zero, marcado em cima; o minimo e negativo
        {
            g.setColour (light); g.fillEllipse (Rect (5.6f, 5.6f).withCentre (c.translated (-27, 27)));
            const Rect box = Rect (14, 13).withCentre ({ c.x + 0.5f, c.y - 45 });
            plate (g, rounded (box, 2.5f), brushed, { 1.4f, 0.7f * shine(), 0.7f }, { 0.4f, 2.0f, { 0.8f, 1.0f } });
            g.setColour (light); g.drawEllipse (Rect (4.6f, 4.6f).withCentre (box.getCentre()), 1.5f);
        }
        knob (g, c, r, silver);
    }
    title ("Wave", 153, 25); title ("Vib/PWM", 153, 246); title ("Speed", 152, 282);
    title ("Cutoff", 287, 180); title ("Resonance", 287, 228); title ("AR Int", 360, 238); title ("Velo Filter", 397, 283);
    title ("Volume", 573, 130); title ("Velo Volume", 546, 283);

    // o caminho da onda: dela saem o vibrato, da serra, e a largura do pulso, do arco
    const float one = Pixels (g).line (1.3f);
    Path wires, shapes;
    wires.startNewSubPath (119, 132); wires.lineTo (119, 247); wires.lineTo (124, 247); wires.startNewSubPath (187, 132); wires.lineTo (187, 247); wires.lineTo (182, 247);
    shapes.startNewSubPath (97, 143); shapes.lineTo (97, 133); shapes.lineTo (110, 143); shapes.lineTo (110, 133);
    shapes.startNewSubPath (91, 119); shapes.lineTo (91, 108.5f); shapes.lineTo (100, 108.5f); shapes.lineTo (100, 119); shapes.lineTo (109, 119); shapes.lineTo (109, 108.5f);
    shapes.startNewSubPath (197, 143); shapes.lineTo (197, 133); shapes.lineTo (206, 133); shapes.lineTo (206, 143); shapes.lineTo (215, 143); shapes.lineTo (215, 133);
    for (const auto* p : { &wires, &shapes })
    {
        g.setColour (shade.withMultipliedAlpha (0.7f)); g.strokePath (*p, juce::PathStrokeType (one), AffineTransform::translation (0.9f, 0.9f));
        g.setColour (light.withMultipliedAlpha (0.9f)); g.strokePath (*p, juce::PathStrokeType (one));
    }
    g.setColour (full);
    for (float a : { -135.0f, -90.0f, 135.0f }) g.fillEllipse (Rect (6, 6).withCentre (polar (kWave, 50, a)));
    slanted (g, "RXE", { 42, 439 }, 15.0f, shade, Face::Heavy, 0.0f, 0.0f);
    slanted (g, "RXE", { 41, 438 }, 15.0f, light, Face::Heavy, 0.0f, 0.0f);
}

void moving (Graphics& g, const FaceSpot& s, float v)
{
    const Colour cyan (0xff12e6e0);
    if (s.kind == Kind::Slider) thumb (g, { s.way.getCentreX(), s.way.getBottom() - s.way.getHeight() * placeOf (*s.control, v) }, 10.0f, cyan);
    if (s.kind == Kind::Knob) led (g, polar (s.centre, s.radius * (s.radius > 40.0f ? 0.66f : 0.55f), s.angle (placeOf (*s.control, v))), s.radius > 20.0f ? 3.0f : 1.9f, cyan);
    if (s.kind != Kind::List) return;
    const bool left = s.area.getX() < 100.0f;
    for (int i = 0; i < (int) s.keys.size(); ++i)
    {
        const auto& key = s.keys[(size_t) i];
        if (key.shape.isEmpty()) continue;
        const bool on = i == s.keyOf (v);
        if (on) sink (g, key.shape, 8.0f, 0.5f);
        label (g, utf8 (s.control->choices[(size_t) i]), key.centre, left ? 10.0f : 8.8f, pick (0xfff1eee9, on ? 0xffffffff : 0xffcfcac2), Face::Label, pick (0x70000000, 0x90000000), left ? Align::Centre : Align::Left);
    }
}
}
}

// ====================================================================
std::vector<FaceSpot> arrange (Synth s)
{
    switch (s)
    {
        case Synth::Rx1: return rx1::arrange();
        case Synth::RxM: return rxm::arrange();
        case Synth::RxP: return rxp::arrange();
        case Synth::RxE: return rxe::arrange();
        case Synth::Rfm2: return rfm2::arrange();
        default: return {};
    }
}

void paintStill (Graphics& g, Synth s, const std::vector<FaceSpot>& list)
{
    switch (s)
    {
        case Synth::Rx1: rx1::still (g, list); break;
        case Synth::RxM: rxm::still (g, list); break;
        case Synth::RxP: rxp::still (g, list); break;
        case Synth::RxE: rxe::still (g, list); break;
        case Synth::Rfm2: rfm2::still (g, list); break;
        default: break;
    }
}

void paintMoving (Graphics& g, Synth s, const FaceSpot& spot, const es3::Patch& patch, float amount)
{
    const float v = spot.control != nullptr ? juce::jlimit (spot.control->min, spot.control->max, spot.control->get (patch)) : amount;
    auto band = [&] (Point at, Colour colour, Colour under) { if (spot.control != nullptr && String (spot.control->name) == "Resonance") bandMark (g, at, (es3::ResonanceBand) juce::roundToInt (patch[es3::P::Flt2Band]), colour, under); };
    const Colour engraved (0xff3e3e46);                     // gravado no meio do botao, como no ES3
    switch (s)
    {
        case Synth::Rx1: rx1::moving (g, spot, v, spot.second != nullptr ? juce::jlimit (spot.second->min, spot.second->max, spot.second->get (patch)) : 0.0f); band ({ 350.5f, 199 }, pick (0xff0f3a16, 0xffc5ee9c), pick (0x60ffffff, 0x99000000)); break;
        case Synth::RxM: rxm::moving (g, spot, v); band ({ 313, 378 }, pick (0xffecedf0, 0xffeef0f5), black (0.6f)); break;
        case Synth::RxP: rxp::moving (g, spot, v); band (rxp::kReso, engraved, white (0.55f)); break;
        case Synth::RxE: rxe::moving (g, spot, v); band (rxe::kReso, engraved, white (0.55f)); break;
        case Synth::Rfm2: rfm2::moving (g, spot, v); break;
        default: break;
    }
}

} // namespace ui::replicas
