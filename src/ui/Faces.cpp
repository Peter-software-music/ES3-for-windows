#include "Faces.h"

#include "Replicas.h"

namespace ui
{

using es3::FamilyControl;
using es3::Synth;

namespace
{
// As ondas, a 45 graus uma da outra; dali em diante, a largura do pulso.
struct WaveTurn { float square, turn; };
WaveTurn waveTurn (const FamilyControl& c) { return c.min == 0.0f ? WaveTurn { 2.0f, 1.0f / 3.0f } : WaveTurn { 2.0f, 1.0f / 6.0f }; }
}
float placeOf (const FamilyControl& c, float v)
{
    if (c.reading != es3::Reading::Pulse) return c.place (v);
    const auto [square, turn] = waveTurn (c);
    return v <= square ? turn * (v - c.min) / (square - c.min) : turn + (1.0f - turn) * (v - square) / (c.max - square);
}
float centreOf (const FamilyControl& c) { return c.min < 0.0f && c.max > 0.0f && c.reading != es3::Reading::BendDown && c.reading != es3::Reading::Decibels && c.reading != es3::Reading::Rate ? placeOf (c, 0.0f) : 0.0f; }

int FaceSpot::keyOf (float v) const { return juce::roundToInt ((v - control->min) / (control->max - control->min) * (float) (keys.size() - 1)); }
float FaceSpot::valueOf (int key) const { return control->min + (control->max - control->min) * (float) key / (float) (keys.size() - 1); }

namespace
{
constexpr float kSweep = 135.0f;

float valueAt (const FamilyControl& c, float x)
{
    x = juce::jlimit (0.0f, 1.0f, x);
    if (c.reading != es3::Reading::Pulse) return c.valueAt (x);
    const auto [square, turn] = waveTurn (c);
    return std::round (x <= turn ? c.min + (square - c.min) * x / turn : square + (c.max - square) * (x - turn) / (1.0f - turn));
}
bool isResonance (const FamilyControl& c) { return String (c.name) == "Resonance"; }                  // nos quatro paineis que a tem, e a do filtro 2
bool isStepped (const FamilyControl& c) { return c.isStepped() || c.reading == es3::Reading::Pulse || (c.reading == es3::Reading::Number && c.max > 9.0f); }

// ==================================================================== pecas
void outline (Graphics& g, const juce::Path& p, Colour light, Colour dark, float one)
{
    g.setColour (light);
    g.strokePath (p, juce::PathStrokeType (one), juce::AffineTransform::translation (0.0f, one));
    g.setColour (dark);
    g.strokePath (p, juce::PathStrokeType (one));
}

// Um rebaixo na chapa: escuro em cima, com um fio de luz embaixo
void recess (Graphics& g, const juce::Path& p, Colour fill, float depth = 5.0f)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    const auto r = p.getBounds();
    g.setGradientFill (juce::ColourGradient (fill.darker (0.45f), 0, r.getY(), fill, 0, r.getY() + juce::jmin (46.0f, 0.4f * r.getHeight()), false));
    g.fillPath (p);
    {
        const Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (p);
        for (int i = 5; i > 0; --i)
        {
            g.setColour (juce::Colours::black.withAlpha (0.07f));
            g.strokePath (p, juce::PathStrokeType (depth * 0.4f * (float) i), juce::AffineTransform::translation (0.0f, 0.5f * (float) i));
        }
    }
    outline (g, p, juce::Colours::white.withAlpha (0.24f), juce::Colours::black.withAlpha (0.75f), one);
}

// Uma chapa sobre a outra, com sombra e a quina iluminada
void raise (Graphics& g, const juce::Path& p, Colour high, Colour low)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    const auto r = p.getBounds();
    for (int i = 7; i > 0; --i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.05f));
        g.strokePath (p, juce::PathStrokeType (1.7f * (float) i), juce::AffineTransform::translation (0.0f, 2.2f));
    }
    g.setGradientFill (juce::ColourGradient (high, 0, r.getY(), low, 0, r.getBottom(), false));
    g.fillPath (p);
    {
        const Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (p);
        brushed (g, r, 0.035f, 61);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.55f), 0, r.getY(), juce::Colours::white.withAlpha (0.03f), 0, r.getBottom(), false));
        g.strokePath (p, juce::PathStrokeType (2.0f * one), juce::AffineTransform::translation (0.0f, one));
    }
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.strokePath (p, juce::PathStrokeType (one));
}

juce::Path rounded (Rect r, float corner) { juce::Path p; p.addRoundedRectangle (r, corner); return p; }
juce::Path round (Point c, float r)       { juce::Path p; p.addEllipse (Rect (2 * r, 2 * r).withCentre (c)); return p; }

void screw (Graphics& g, Point c, Colour metalColour, float turn)
{
    const Pixels px (g);
    const auto m = px (c);
    recess (g, round (m, 5.4f), metalColour.darker (1.2f), 1.5f);
    g.setGradientFill (juce::ColourGradient (metalColour.brighter (0.9f), m.x - 3.0f, m.y - 4.0f, metalColour.darker (0.7f), m.x + 3.0f, m.y + 4.0f, false));
    g.fillPath (round (m, 4.3f));
    for (float a : { turn, turn + 90.0f })
    {
        g.setColour (juce::Colours::black.withAlpha (0.75f));
        g.drawLine ({ polar (m, 2.7f, a), polar (m, 2.7f, a + 180.0f) }, px.line (1.1f));
    }
}

// Corpo do botao giratorio: estrias na borda e o topo de metal torneado, com dois reflexos
void knobBody (Graphics& g, Point centre, float r, Colour colour)
{
    const Pixels px (g);
    const auto c = px (centre);
    for (int i = 7; i > 0; --i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.075f));
        g.fillEllipse (Rect (2 * r + 1.6f * (float) i, 2 * r + 1.6f * (float) i).withCentre (c.translated (0.05f * r + 0.6f, 0.13f * r + 1.2f)));
    }
    g.setColour (juce::Colours::black.withAlpha (0.9f));
    g.fillEllipse (Rect (2 * r + 1.4f, 2 * r + 1.4f).withCentre (c));
    g.setGradientFill (juce::ColourGradient (colour.brighter (0.7f), c.x - 0.6f * r, c.y - 0.8f * r, colour.darker (0.95f), c.x + 0.6f * r, c.y + 0.85f * r, false));
    g.fillEllipse (Rect (2 * r, 2 * r).withCentre (c));
    const int ribs = juce::jlimit (28, 72, juce::roundToInt (r * 1.7f));
    for (int i = 0; i < ribs; ++i)
    {
        const float a = 360.0f * (float) i / (float) ribs;
        g.setColour (juce::Colours::black.withAlpha (0.38f));
        g.drawLine ({ polar (c, 0.83f * r, a), polar (c, 0.985f * r, a) }, 0.055f * r);
    }
    const float top = 0.80f * r;
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (Rect (2 * top + 1.6f, 2 * top + 1.6f).withCentre (c.translated (0.0f, 0.5f)));
    g.setGradientFill (juce::ColourGradient (colour.brighter (0.45f), c.x - 0.5f * top, c.y - top, colour.darker (0.35f), c.x + 0.5f * top, c.y + top, false));
    g.fillEllipse (Rect (2 * top, 2 * top).withCentre (c));
    {
        const Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (round (c, top - 0.3f));
        for (float beam : { -42.0f, 138.0f })
            for (int i = 6; i > 0; --i)                                                  // leques cada vez mais estreitos: a luz se concentra no meio
            {
                juce::Path fan;
                fan.addPieSegment (Rect (2 * top, 2 * top).withCentre (c), juce::degreesToRadians (beam - 6.0f * (float) i), juce::degreesToRadians (beam + 6.0f * (float) i), 0.0f);
                g.setColour (juce::Colours::white.withAlpha (0.055f));
                g.fillPath (fan);
            }
    }
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.drawEllipse (Rect (2 * top - 1.0f, 2 * top - 1.0f).withCentre (c), px.line (1.0f));
}

void litKey (Graphics& g, Rect area, bool on, Colour lit, Colour base)
{
    const Pixels px (g);
    const auto r = px (area);
    const float one = px.line (1.0f), corner = 2.6f;
    if (on)
        for (int i = 4; i > 0; --i) { g.setColour (lit.withAlpha (0.07f)); g.fillRoundedRectangle (r.expanded (1.2f * (float) i), corner + (float) i); }
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.fillRoundedRectangle (r, corner);
    const auto in = r.reduced (one);
    const auto high = on ? lit.brighter (0.35f) : base.brighter (0.32f), low = on ? lit.darker (0.35f) : base.darker (0.25f);
    g.setGradientFill (juce::ColourGradient (high, 0, in.getY(), low, 0, in.getBottom(), false));
    g.fillRoundedRectangle (in, corner - 0.6f * one);
    g.setColour (juce::Colours::white.withAlpha (on ? 0.5f : 0.2f));
    g.fillRect (in.withHeight (one).reduced (1.6f, 0.0f));
}

void cap (Graphics& g, Rect area, Colour metalColour, Colour lit, bool upright)
{
    const Pixels px (g);
    const auto r = px (area);
    const float one = px.line (1.0f);
    for (int i = 4; i > 0; --i) { g.setColour (juce::Colours::black.withAlpha (0.09f)); g.fillRoundedRectangle (r.expanded (0.6f * (float) i).translated (0.0f, 1.8f), 2.0f + 0.6f * (float) i); }
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (r, 2.0f);
    const auto in = r.reduced (one);
    juce::ColourGradient face (metalColour.brighter (0.95f), in.getX(), in.getY(), metalColour.darker (0.55f), upright ? in.getX() : in.getRight(), upright ? in.getBottom() : in.getY(), false);
    face.addColour (0.46, metalColour.brighter (0.15f));
    face.addColour (0.54, metalColour.darker (0.2f));
    g.setGradientFill (face);
    g.fillRoundedRectangle (in, 1.4f);
    g.setColour (lit);
    if (upright) g.fillRect (px (Rect (in.getX() + 1.0f, in.getCentreY() - 0.7f, in.getWidth() - 2.0f, 1.4f)));
    else         g.fillRect (px (Rect (in.getCentreX() - 0.7f, in.getY() + 1.0f, 1.4f, in.getHeight() - 2.0f)));
}

void glowBar (Graphics& g, Rect r, Colour lit)
{
    if (r.getWidth() < 0.2f || r.getHeight() < 0.2f) return;
    g.setColour (lit.withAlpha (0.16f)); g.fillRoundedRectangle (r.expanded (1.8f), 2.5f);
    g.setColour (lit);                   g.fillRoundedRectangle (r, 1.2f);
}

Rect keyArea (const FaceSpot& s, int i)
{
    const int n = (int) s.control->choices.size();
    if (s.kind == FaceSpot::Kind::Row) { const float w = (s.area.getWidth() - 3.0f * (float) (n - 1)) / (float) n; return { s.area.getX() + (w + 3.0f) * (float) i, s.area.getY(), w, s.area.getHeight() }; }
    const float h = n > 6 ? 12.0f : n == 6 ? 12.0f : n == 5 ? 17.0f : s.area.getWidth() > 70.0f ? 18.0f : 15.0f;
    const float step = n > 1 ? (s.area.getHeight() - h) / (float) (n - 1) : 0.0f;
    return { s.area.getX(), s.area.getY() + step * (float) i, s.area.getWidth(), h };
}

constexpr Icon kLfoShapes[] { Icon::Triangle, Icon::SawUp, Icon::SawDown, Icon::SquareBi, Icon::RandomStep, Icon::RandomSmooth };
}

// ==================================================================== montagem
FacePanel::FacePanel (Services& s) : services (s)
{
    setVisible (false);
    addAndMakeVisible (backdrop);
}

void FacePanel::show (Synth s)
{
    const bool visible = es3::isFamily (s);
    if (visible == isVisible() && (! visible || (s == synth && modern == modernSkin()))) return;
    if (held >= 0) end();
    held = -1;
    if (visible && (s != synth || modern != modernSkin())) { synth = s; arrange(); backdrop.redraw(); }
    setVisible (visible);
    refresh();
}

void FacePanel::redraw()
{
    if (es3::isFamily (synth) && modern != modernSkin()) { if (held >= 0) end(); held = -1; arrange(); }
    backdrop.redraw();
    repaint();
}

void FacePanel::refresh()
{
    if (! isVisible()) return;
    const auto now = services.processor.getPatch();
    bool same = true;
    for (int i = 0; i < es3::kNumParams && same; ++i) same = now[i] == patch[i];
    if (same) return;
    patch = now;
    repaint();
}

float FacePanel::value (const FamilyControl& c) const { return juce::jlimit (c.min, c.max, c.get (patch)); }

FacePanel::Style FacePanel::style() const
{
    auto s = [this]() -> Style
    {
        switch (synth)          //    chapa em cima, embaixo       rebaixos             letras               letras fracas        luz                  botoes              contorno
        {
            case Synth::Rx1:  return { Colour (0xff5d7a6c), Colour (0xff31463d), Colour (0xff16231e), Colour (0xffe3f1e6), Colour (0xffa4bfae), Colour (0xffa6f24f), Colour (0xff87938c), Colour (0xff47604f) };
            case Synth::RxM:  return { Colour (0xff963b32), Colour (0xff4b1613), Colour (0xff210a0a), Colour (0xfffbe6da), Colour (0xffdba491), Colour (0xffffb236), Colour (0xff57504e), Colour (0xff7c2f28) };
            case Synth::RxP:  return { Colour (0xff6d8fae), Colour (0xff304a63), Colour (0xff101d2a), Colour (0xffeaf4fc), Colour (0xffaac5dc), Colour (0xff63d3ff), Colour (0xffa3afba), Colour (0xff4b6b88) };
            case Synth::RxE:  return { Colour (0xff8b8a55), Colour (0xff46472a), Colour (0xff1c1d11), Colour (0xfff8f5dd), Colour (0xffcfcb9d), Colour (0xffffe05a), Colour (0xff6a6552), Colour (0xff6d6c40) };
            default:          return { Colour (0xff5b5a77), Colour (0xff2a2940), Colour (0xff12111e), Colour (0xffeeecfb), Colour (0xffb3b0d2), Colour (0xffff8b4a), Colour (0xff7a798c), Colour (0xff48466a) };
        }
    }();
    return s;
}

void FacePanel::arrange()
{
    modern = modernSkin();
    if (! modern) { list = replicas::arrange (synth); return; }
    list.clear();
    auto find = [this] (const char* name) { return es3::familyControl (synth, name); };
    auto put = [&] (Kind kind, const char* name, Rect area, String caption = {}, bool pictures = false, const char* second = nullptr)
    {
        const auto* c = find (name);
        jassert (c != nullptr);
        Spot s { kind, c, second != nullptr ? find (second) : nullptr, area.translated (0.0f, -(float) kHeader), std::move (caption), pictures };        // aqui embaixo, as posicoes contam a partir do alto da janela
        s.centre = s.area.getCentre();
        s.radius = 0.5f * s.area.getWidth();
        s.way = kind == Kind::Fader ? s.area.withSizeKeepingCentre (area.getWidth() - 14.0f, 4.0f) : s.area.withSizeKeepingCentre (4.0f, area.getHeight() - 12.0f);
        if (kind == Kind::List || kind == Kind::Row)
            for (int i = 0; i < (int) c->choices.size(); ++i) { const auto k = keyArea (s, i); s.keys.push_back ({ rounded (k.expanded (1.0f), 1.0f), k.getCentre() }); }
        list.push_back (std::move (s));
    };
    auto knob   = [&] (const char* name, float x, float y, float r, const char* caption) { put (Kind::Knob, name, Rect (2 * r, 2 * r).withCentre ({ x, y }), caption); };
    auto slider = [&] (const char* name, float x, float top, float bottom, const char* caption) { put (Kind::Slider, name, { x - 10.0f, top, 20.0f, bottom - top }, caption); };
    auto span   = [&] (const char* low, const char* high, float x, float top, float bottom, const char* caption) { put (Kind::Span, low, { x - 12.0f, top, 24.0f, bottom - top }, caption, false, high); };
    auto keys   = [&] (const char* name, float x, float y, float w, float h, float step, const char* caption = "", bool pictures = false)
    { put (Kind::List, name, { x, y, w, step * (float) (find (name)->choices.size() - 1) + h }, caption, pictures); };
    auto row    = [&] (const char* name, float x, float y, float w, float h, const char* caption = "") { put (Kind::Row, name, { x, y, w, h }, caption); };
    auto screen = [&] (const char* name, float x, float y, float w, const char* caption) { put (Kind::Screen, name, { x, y, w, 13.0f }, caption); };
    auto lamp   = [&] (const char* name, float x, float y, float w, const char* caption) { put (Kind::Lamp, name, { x, y, w, 15.0f }, caption); };

    switch (synth)
    {
        case Synth::Rx1:
            keys ("Octave", 24, 82, 28, 17, 22);
            knob ("Waveform", 116, 122, 25, "");
            knob ("Sub", 116, 215, 18, "");
            slider ("Osc Mix", 184, 84, 230, "");
            slider ("Cutoff", 242, 84, 230, "Cutoff");
            slider ("Resonance", 290, 84, 230, "Resonance");
            knob ("Drive", 340, 112, 19, "Drive");
            knob ("Key Follow", 340, 192, 19, "Key");
            keys ("Slope", 380, 84, 56, 15, 19);
            lamp ("Filter Boost", 380, 176, 56, "Filter Boost");
            span ("ADSR Vel Min", "ADSR Vel Max", 462, 84, 230, "ADSR\nvia Vel");
            span ("Amp Vel Min", "Amp Vel Max", 516, 84, 230, "Level\nvia Vel");
            keys ("Amp Mode", 540, 84, 44, 15, 19);
            slider ("Attack", 600, 84, 230, "A");
            slider ("Decay", 623, 84, 230, "D");
            slider ("Sustain", 646, 84, 230, "S");
            slider ("Release", 669, 84, 230, "R");
            keys ("LFO Wave", 24, 298, 32, 13, 16.5f, "", true);
            knob ("LFO Rate", 104, 338, 22, "Rate");
            span ("LFO Wheel Min", "LFO Wheel Max", 172, 298, 384, "Int\nvia Whl");
            keys ("LFO Dest", 220, 298, 76, 12, 14.6f);
            keys ("Mod Env Dest", 306, 298, 76, 12, 14.6f);
            span ("Mod Env Vel Min", "Mod Env Vel Max", 430, 298, 384, "Int\nvia Vel");
            knob ("Mod Env Time", 498, 338, 22, "Decay        Attack");
            knob ("Glide", 46, 460, 14, "Glide");
            knob ("Tune", 104, 460, 14, "Tune");
            knob ("Analog", 162, 460, 14, "Analog");
            screen ("Bend Up", 204, 453, 48, "Bender +");
            screen ("Bend Down", 260, 453, 48, "Bender -");
            screen ("Voices", 330, 453, 40, "Voices");
            row ("Chorus", 396, 452, 160, 15, "Chorus");
            knob ("Out Level", 640, 460, 16, "Out Level");
            break;
        case Synth::RxM:
            row ("Octave", 36, 98, 168, 17, "Octave");
            put (Kind::Fader, "Mix", { 36, 160, 168, 20 });
            knob ("Glide", 78, 262, 25, "Glide");
            knob ("Overdrive", 162, 262, 25, "Overdrive");
            knob ("Cutoff", 350, 170, 52, "Cutoff");
            knob ("Resonance", 350, 292, 24, "Resonance");
            knob ("Filter Int", 514, 122, 20, "Int");
            knob ("Filter Decay", 575, 122, 20, "Decay");
            knob ("Filter Velo", 636, 122, 20, "Velo");
            knob ("Volume Decay", 514, 262, 20, "Decay");
            knob ("Volume Velo", 575, 262, 20, "Velo");
            knob ("Volume", 636, 262, 20, "Volume");
            screen ("Bend Up", 458, 456, 50, "Bender +");
            screen ("Bend Down", 520, 456, 50, "Bender -");
            screen ("Tune", 602, 456, 58, "Tune");
            break;
        case Synth::RxP:
            row ("Octave", 28, 82, 230, 16);
            {
                const char* waves[] { "Triangle", "Sawtooth", "Square", "-1 Octave", "-2 Octaves", "Noise" };
                const char* names[] { "", "", "", "-1", "-2", "Noise" };
                for (int i = 0; i < 6; ++i) slider (waves[i], 42.0f + 40.4f * (float) i, 134, 274, names[i]);
            }
            knob ("Cutoff", 342, 138, 33, "Cutoff");
            knob ("Resonance", 440, 138, 27, "Resonance");
            knob ("Key Follow", 320, 244, 18, "Key Follow");
            knob ("Filter Int", 390, 244, 18, "ADSR Int");
            knob ("Filter Velo", 460, 244, 18, "Velo Filter");
            row ("Amp Mode", 522, 82, 150, 16);
            slider ("Attack", 540, 134, 274, "A");
            slider ("Decay", 578, 134, 274, "D");
            slider ("Sustain", 616, 134, 274, "S");
            slider ("Release", 654, 134, 274, "R");
            knob ("Speed", 70, 370, 19, "Speed");
            knob ("Vib/Wah", 150, 370, 19, "Vib / Wah");
            knob ("Overdrive", 278, 370, 19, "Overdrive");
            knob ("Chorus", 358, 370, 19, "Chorus");
            knob ("Volume Velo", 544, 370, 19, "Velo Volume");
            knob ("Volume", 624, 370, 19, "Volume");
            screen ("Bend Up", 458, 456, 50, "Bender +");
            screen ("Bend Down", 520, 456, 50, "Bender -");
            screen ("Tune", 602, 456, 58, "Tune");
            break;
        case Synth::RxE:
            knob ("Wave", 128, 156, 38, "");
            row ("Octave", 58, 262, 140, 16, "Octave");
            knob ("Cutoff", 350, 156, 38, "");
            knob ("Resonance", 280, 270, 19, "Resonance");
            knob ("AR Int", 350, 282, 19, "AR Int");
            knob ("Velo Filter", 420, 270, 19, "Velo Filter");
            keys ("Chorus", 536, 108, 72, 18, 25.5f);
            knob ("Speed", 530, 270, 19, "Speed");
            knob ("Vib/PWM", 614, 270, 19, "Vib / PWM");
            put (Kind::Fader, "Attack", { 96, 360, 232, 20 }, "Attack");
            put (Kind::Fader, "Release", { 96, 392, 232, 20 }, "Release");
            knob ("Velo Volume", 480, 380, 19, "Velo Volume");
            knob ("Volume", 590, 380, 19, "Volume");
            screen ("Bend Up", 458, 456, 50, "Bender +");
            screen ("Bend Down", 520, 456, 50, "Bender -");
            screen ("Tune", 602, 456, 58, "Tune");
            break;
        case Synth::Rfm2:
            screen ("Transpose", 36, 62, 52, "Transpose");
            screen ("Tune", 126, 62, 58, "Tune");
            screen ("Glide", 222, 62, 62, "Glide");
            screen ("Voices", 416, 62, 50, "Voices");
            lamp ("Unison", 510, 61, 58, "Unison");
            screen ("Bend Range", 612, 62, 50, "Bender");
            knob ("Modulator Harmonic", 104, 194, 34, "Harmonic");
            knob ("Modulator Fine", 62, 303, 15, "Fine Tune");
            knob ("Modulator Wave", 146, 303, 15, "Wave");
            knob ("Carrier Harmonic", 596, 194, 34, "Harmonic");
            knob ("Carrier Fine", 554, 303, 15, "Fine Tune");
            lamp ("Fixed Carrier", 612, 298, 52, "Fixed");
            slider ("Mod Attack", 268, 152, 228, "A");
            slider ("Mod Decay", 289, 152, 228, "D");
            slider ("Mod Sustain", 310, 152, 228, "S");
            slider ("Mod Release", 331, 152, 228, "R");
            knob ("Env to Pitch", 384, 188, 18, "Pitch");
            knob ("Env to FM", 442, 188, 18, "FM");
            knob ("FM Intensity", 350, 288, 31, "FM");
            knob ("LFO Rate", 316, 380, 18, "Rate");
            knob ("Vib/FM", 384, 380, 18, "Vibrato / FM");
            knob ("Sub Osc Level", 52, 404, 18, "Sub Osc");
            knob ("Stereo Detune", 106, 404, 18, "Detune");
            knob ("Wheel FM", 160, 404, 18, "Wheel FM");
            knob ("Wheel Vibrato", 214, 404, 18, "Wheel Vib");
            slider ("Vol Attack", 470, 382, 464, "A");
            slider ("Vol Decay", 494, 382, 464, "D");
            slider ("Vol Sustain", 518, 382, 464, "S");
            slider ("Vol Release", 542, 382, 464, "R");
            knob ("Velocity", 592, 414, 18, "Velocity");
            knob ("Main Level", 648, 414, 22, "Main Level");
            list.push_back ({ Kind::Random, nullptr, nullptr, { 264, 462.0f - kHeader, 172, 17 }, "Randomize" });
            break;
        default: break;
    }
}

// ==================================================================== mexer
namespace
{
// Em que ponto do arco esta o mouse: 0 em uma ponta, 1 na outra
float arcPlace (const FaceSpot& s, Point p)
{
    const float middle = 0.5f * (s.from + s.to), a = juce::radiansToDegrees (std::atan2 (p.x - s.centre.x, s.centre.y - p.y));
    return 0.5f + std::remainder (a - middle, 360.0f) / (s.to - s.from);
}
}

int FacePanel::spotAt (Point p) const
{
    for (int i = 0; i < (int) list.size(); ++i)
    {
        const auto& s = list[(size_t) i];
        switch (s.kind)
        {
            case Kind::Knob: if (s.centre.getDistanceFrom (p) <= s.radius + 4.0f) return i; break;
            case Kind::Arc: if (std::fabs (s.centre.getDistanceFrom (p) - s.radius) <= 11.0f && arcPlace (s, p) > -0.08f && arcPlace (s, p) < 1.08f) return i; break;
            case Kind::List: case Kind::Row: for (const auto& k : s.keys) if (k.shape.contains (p)) return i; break;
            case Kind::Slider: case Kind::Span: if (s.area.expanded (1.0f, 4.0f).contains (p)) return i; break;
            default: if (s.area.expanded (1.0f).contains (p)) return i; break;
        }
    }
    return -1;
}

void FacePanel::begin (const FamilyControl& c) { services.processor.aboutToChange (c.name); touched.clear(); }

void FacePanel::end()
{
    for (int p : touched) services.processor.param (p).endChangeGesture();
    touched.clear();
    moving = nullptr;
}

// Um controle pode mudar varios parametros do ES3: so os que mudaram de fato sao escritos.
void FacePanel::change (const FamilyControl& c, float v)
{
    const auto before = services.processor.getPatch();
    auto after = before;
    c.set (after, juce::jlimit (c.min, c.max, v));
    for (int i = 0; i < es3::kNumParams; ++i)
    {
        if (after[i] == before[i]) continue;
        auto& p = services.processor.param (i);
        if (std::find (touched.begin(), touched.end(), i) == touched.end()) { touched.push_back (i); p.beginChangeGesture(); }
        p.setFromUi (after[i]);
    }
    refresh();
}

void FacePanel::once (const FamilyControl& c, float v) { begin (c); change (c, v); end(); }

void FacePanel::tell (const Spot& s, const FamilyControl& c)
{
    services.showValue (s.area.translated (0.0f, (float) kHeader), { { String (c.name), utf8 (c.text (value (c))) } });
}

void FacePanel::menu (const Spot& s, const FamilyControl& c)
{
    juce::PopupMenu m;
    auto& processor = services.processor;
    const bool choices = ! c.choices.empty();
    constexpr int kFirst = 100;
    const bool resonance = isResonance (c);
    if (! choices || s.kind != Kind::Screen)
    {
        m.addItem (1, String (c.name) + "  =  " + utf8 (c.text (value (c))), false);
        m.addSeparator();
        m.addItem (2, say ("Restaurar valor padrão  (", "Reset to default  (") + utf8 (c.text (c.start)) + ")");
        if (resonance)
        {
            m.addSeparator();
            addBandMenu (m, juce::roundToInt (processor.param (es3::P::Flt2Band).get()));
        }
        m.addSeparator();
        m.addItem (3, say ("Desfazer", "Undo"), processor.canUndo());
        m.addItem (4, say ("Refazer", "Redo"), processor.canRedo());
    }
    else
        for (int i = 0; i < (int) c.choices.size(); ++i) m.addItem (kFirst + i, utf8 (c.choices[(size_t) i]), true, i == juce::roundToInt (value (c) - c.min));
    const auto options = juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (s.area.getSmallestIntegerContainer()));
    services.showMenu (m, options, [this, &c, safe = juce::Component::SafePointer<FacePanel> (this)] (int choice)
    {
        if (safe == nullptr) return;
        if (choice == 2) once (c, c.start);
        if (choice == 3) services.processor.undo();
        if (choice == 4) services.processor.redo();
        if (choice >= kFirst) { once (c, c.min + (float) (choice - kFirst)); return; }
        if (choice >= kBandItem)
        {
            auto& p = services.processor.param (es3::P::Flt2Band);
            services.processor.aboutToChange (String (es3::spec (es3::P::Flt2Band).name));
            p.beginChangeGesture();
            p.setFromUi ((float) (choice - kBandItem));
            p.endChangeGesture();
        }
    });
}

void FacePanel::mouseDown (const juce::MouseEvent& e)
{
    if (held >= 0) end();
    held = spotAt (e.position);
    if (held < 0) return;
    const auto& s = list[(size_t) held];
    last = e.position;
    if (s.kind == Kind::Random) { if (e.position.x < s.area.getRight() - 50.0f) { randomise(); held = -1; } else position = amount; return; }

    moving = s.control;
    if (s.second != nullptr)                                                       // o cursor mais perto; juntos, o que o desenho poe do lado do mouse
    {
        const float low = placeOf (*s.control, value (*s.control)), high = placeOf (*s.second, value (*s.second)), length = s.way.getHeight();
        const float at = (s.way.getBottom() - e.position.y) / length;
        if (std::fabs (low - high) * length < 5.0f ? (modern ? e.position.x > s.way.getCentreX() : at > low) : std::fabs (at - high) < std::fabs (at - low)) moving = s.second;
    }
    const auto& c = *moving;
    if (e.mods.isPopupMenu() || (s.kind == Kind::Screen && ! c.choices.empty())) { menu (s, c); held = -1; moving = nullptr; return; }
    if (s.kind == Kind::Lamp) { once (c, value (c) > 0.5f ? 0.0f : 1.0f); held = -1; return; }
    if (s.kind == Kind::List || s.kind == Kind::Row)
    {
        for (int i = 0; i < (int) s.keys.size(); ++i)
            if (s.keys[(size_t) i].shape.contains (e.position))
            {
                once (c, s.valueOf (s.keys.front().shape.isEmpty() && s.keyOf (value (c)) == i ? 0 : i));                       // sem uma tecla para desligar, a acesa desliga
                break;
            }
        held = -1;
        return;
    }
    position = placeOf (c, value (c));
    begin (c);
    tell (s, c);
}

void FacePanel::mouseDrag (const juce::MouseEvent& e)
{
    if (held < 0) return;
    const auto& s = list[(size_t) held];
    const auto moved = e.position - last;
    last = e.position;
    const float fine = e.mods.isShiftDown() ? 0.1f : 1.0f;
    if (s.kind == Kind::Random)
    {
        position += -moved.y / 120.0f * fine;
        amount = juce::jlimit (0.01f, 1.0f, position);
        repaint();
        return;
    }
    if (moving == nullptr) return;
    constexpr float speeds[] = { 2.0f, 1.0f, 0.55f };
    const float knob = 170.0f * speeds[(size_t) juce::jlimit (0, 2, services.prefs.knobSpeed)];
    if (s.kind == Kind::Fader) position += moved.x / s.way.getWidth() * fine;
    else if (s.kind == Kind::Slider || s.kind == Kind::Span) position -= moved.y / s.way.getHeight() * fine;
    else if (s.kind == Kind::Arc)                                                  // so conta o que anda ao longo do arco
    {
        const float a = juce::degreesToRadians (s.angle (juce::jlimit (0.0f, 1.0f, position)));
        position += (moved.x * std::cos (a) + moved.y * std::sin (a)) / (s.radius * juce::degreesToRadians (s.to - s.from)) * fine;
    }
    else position -= moved.y / knob * fine;
    change (*moving, valueAt (*moving, position));
    tell (s, *moving);
}

void FacePanel::mouseUp (const juce::MouseEvent&)
{
    if (held < 0) return;
    held = -1;
    end();
    services.hideValue (0.45);
}

void FacePanel::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int i = spotAt (e.position);
    if (i < 0 || e.mods.isPopupMenu()) return;
    const auto& s = list[(size_t) i];
    if (s.kind == Kind::Random || s.kind == Kind::Lamp || s.kind == Kind::List || s.kind == Kind::Row) return;
    const auto* c = moving != nullptr ? moving : s.control;
    end();
    once (*c, c->start);
}

void FacePanel::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int i = spotAt (e.position);
    if (i < 0 || held >= 0 || w.deltaY == 0.0f || ! services.prefs.wheel || list[(size_t) i].control == nullptr) return;
    const auto& s = list[(size_t) i];
    const auto& c = s.second != nullptr && e.position.x > s.area.getCentreX() ? *s.second : *s.control;
    wheel += w.deltaY * (w.isReversed ? -1.0f : 1.0f) * 4.0f;
    const bool stepped = isStepped (c) || c.reading == es3::Reading::Choice || ! s.keys.empty();
    if (stepped && std::fabs (wheel) < 1.0f) return;
    if (! s.keys.empty()) once (c, s.valueOf (juce::jlimit (0, (int) s.keys.size() - 1, s.keyOf (value (c)) + (wheel > 0 ? 1 : -1))));
    else if (stepped) once (c, value (c) + (wheel > 0 ? 1.0f : -1.0f));
    else once (c, valueAt (c, placeOf (c, value (c)) + wheel * (e.mods.isShiftDown() ? 0.002f : 0.02f)));
    wheel = 0.0f;
    tell (s, c);
    services.hideValue (0.8);
}

// Sorteia tudo menos afinacao, volume e o jeito de tocar.
void FacePanel::randomise()
{
    static const juce::StringArray fixed { "Voices", "Unison", "Transpose", "Tune", "Main Level", "Glide", "Bend Range", "Carrier Fine", "Modulator Fine", "Fixed Carrier" };
    services.processor.aboutToChange ("Randomize");
    touched.clear();
    for (const auto& c : es3::familyControls (synth))
        if (! fixed.contains (c.name)) change (c, valueAt (c, placeOf (c, value (c)) + amount * (dice.nextFloat() - placeOf (c, value (c)))));
    end();
}

// ==================================================================== o que nao se move
void FacePanel::paintStill (Graphics& g, const Spot& s, const Style& st)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    const auto r = s.area;
    auto name = [&] (float y)
    {
        for (const auto& line : juce::StringArray::fromLines (s.caption)) { if (line.isNotEmpty()) text (g, line, { r.getCentreX(), y }, 5.6f, st.ink, Face::VectorBold); y += 9.5f; }
    };
    switch (s.kind)
    {
        case Kind::Knob:
        {
            const auto c = r.getCentre();
            const float radius = 0.5f * r.getWidth(), ring = radius + juce::jmax (4.0f, 0.14f * radius);
            const int marks = radius > 30.0f ? 20 : 10;
            for (int i = 0; i <= marks; ++i)
            {
                const float a = -kSweep + 2.0f * kSweep * (float) i / (float) marks;
                const bool big = i % (marks / 2) == 0;
                g.setColour (st.soft.withAlpha (big ? 0.95f : 0.5f));
                g.drawLine ({ polar (c, ring + 2.6f, a), polar (c, ring + (big ? 5.6f : 4.4f), a) }, one);
            }
            arc (g, c, ring, -kSweep, kSweep, px.line (radius > 30.0f ? 4.0f : 3.0f), juce::Colours::black.withAlpha (0.55f), true);
            knobBody (g, c, radius, st.knob);
            name (r.getBottom() + (radius > 30.0f ? 15.0f : 13.0f));
            break;
        }
        case Kind::Slider: case Kind::Span: case Kind::Fader:
        {
            const auto way = s.way;
            const bool flat = s.kind == Kind::Fader;
            for (int i = 0; i <= 10; ++i)
            {
                const float u = 0.1f * (float) i;
                g.setColour (st.soft.withAlpha (i % 5 == 0 ? 0.85f : 0.4f));
                if (flat) { const float x = px (way.getX() + way.getWidth() * u); g.fillRect (Rect (x, way.getY() - (i % 5 == 0 ? 8.0f : 6.5f), one, i % 5 == 0 ? 5.0f : 3.5f)); }
                else      { const float y = px (way.getBottom() - way.getHeight() * u), w = i % 5 == 0 ? 4.0f : 2.5f; g.fillRect (Rect (way.getX() - 4.0f - w, y, w, one)); g.fillRect (Rect (way.getRight() + 4.0f, y, w, one)); }
            }
            recess (g, rounded (way.expanded (flat ? 5.0f : 1.6f, flat ? 1.6f : 5.0f), 3.4f), juce::Colour (0xff0b0d0d), 1.6f);
            if (flat) text (g, s.caption, { r.getX() - 6.0f, r.getCentreY() }, 5.8f, st.ink, Face::VectorBold, Align::Right);
            else name (r.getBottom() + 9.0f);
            break;
        }
        case Kind::Screen:
            recess (g, rounded (r.expanded (1.5f), 3.0f), juce::Colour (0xff050807), 1.5f);
            name (r.getBottom() + 11.0f);
            break;
        case Kind::Row: name (r.getBottom() + 11.0f); break;
        case Kind::Arc: case Kind::List: case Kind::Lamp: case Kind::Random: break;
    }
}

void FacePanel::paintBackdrop (Graphics& g)
{
    if (! modern) { replicas::paintStill (g, synth, list); return; }
    const Pixels px (g);
    const auto st = style();
    const Rect page (0, 0, kWidth, kHeight - kHeader);
    g.setGradientFill (juce::ColourGradient (st.high, 0, 0, st.low, 0, page.getBottom(), false));
    g.fillRect (page);
    brushed (g, page, 0.05f, 71 + (int) synth);
    {
        juce::ColourGradient shine (juce::Colours::white.withAlpha (0.16f), 220, 0, juce::Colours::transparentWhite, 220, 330, true);        // a luz do alto
        g.setGradientFill (shine);
        g.fillRect (page);
    }

    auto at = [] (Rect r) { return r.translated (0.0f, -(float) kHeader); };
    auto title = [&] (const String& s, float x, float y, Align align = Align::Left) { text (g, s, { x, y - (float) kHeader }, 7.4f, st.ink, Face::Heavy, align); };
    auto small = [&] (const String& s, float x, float y, Align align = Align::Centre) { text (g, s, { x, y - (float) kHeader }, 5.4f, st.soft, Face::VectorBold, align); };
    auto wave  = [&] (Icon i, float x, float y, float w = 12.0f, float h = 7.0f) { icon (g, i, { x, y - (float) kHeader }, w, h, st.ink, 1.1f); };
    auto well  = [&] (Rect r, float corner = 7.0f) { recess (g, rounded (at (r), corner), st.well.interpolatedWith (st.low, 0.35f)); };
    auto logo  = [&] (float x, float y, float size, Align align)
    {
        const String name (es3::synthInfo (synth).name);
        text (g, name, { x, y - (float) kHeader + px.line (1.0f) }, size, juce::Colours::black.withAlpha (0.7f), Face::Heavy, align);
        text (g, name, { x, y - (float) kHeader }, size, st.lit, Face::Heavy, align);
    };
    const float corner = 10.0f;
    for (auto [x, y] : { std::pair { corner, 50.0f }, { kWidth - corner, 50.0f }, { corner, 504.0f }, { kWidth - corner, 504.0f } }) if (synth != Synth::Rx1) screw (g, { x, y - (float) kHeader }, st.knob, 20.0f + x * 0.3f + y);

    switch (synth)
    {
        case Synth::Rx1:
        {
            well ({ 12, 50, 196, 214 }); well ({ 214, 50, 272, 214 }); well ({ 492, 50, 196, 214 });
            well ({ 12, 270, 536, 156 }); well ({ 12, 432, 676, 72 });
            title ("Oscillator", 24, 64); title ("Filter", 226, 64); title ("Amplifier", 504, 64);
            title ("LFO", 24, 284); title ("Router", 301, 284, Align::Centre); title ("Modulation Envelope", 536, 284, Align::Right);
            small ("Wave", 116, 167);
            // as formas em volta do botao: triangulo, serra, quadrada e pulso cada vez mais fino
            const std::pair<Icon, float> shapes[] { { Icon::Triangle, 0.0f }, { Icon::Saw, 1.0f / 6.0f }, { Icon::Square, 1.0f / 3.0f }, { Icon::Pulse, 2.0f / 3.0f }, { Icon::ThinPulse, 1.0f } };
            for (const auto& [i, x] : shapes) { const auto p = polar ({ 116, 122 }, 44.0f, -kSweep + 2 * kSweep * x); wave (i, p.x, p.y, 11, 6); }
            small ("Sub", 116, 184);
            small ("Osc", 184, 78); small ("Sub", 184, 244);
            small ("LFO", 258, 291); small ("Env", 344, 291);
            for (int i = 0; i < 6; ++i)                                             // os fios do Router
            {
                g.setColour (st.soft.withAlpha (0.4f));
                g.fillRect (px (Rect (297.0f, 303.6f - kHeader + 14.6f * (float) i, 8.0f, px.line (1.0f))));
            }
            raise (g, rounded (at ({ 556, 272, 130, 152 }), 8.0f), st.high.brighter (0.15f), st.edge);
            logo (621, 336, 30.0f, Align::Centre);
            text (g, "Virtual Analog", { 621, 372 - (float) kHeader }, 6.0f, st.ink, Face::VectorBold);
            discLogo (g, { 621, 400 - (float) kHeader }, 9.0f);
            break;
        }
        case Synth::RxM:
        {
            for (float side : { -1.0f, 1.0f })                                      // duas asas em volta do disco
            {
                juce::Path wing;
                auto p = [&] (float x, float y) { return Point (350.0f + side * x, y - (float) kHeader); };
                wing.startNewSubPath (p (326, 200)); wing.lineTo (p (326, 330)); wing.lineTo (p (96, 330)); wing.quadraticTo (p (166, 195), p (84, 60)); wing.lineTo (p (326, 60)); wing.closeSubPath();
                raise (g, wing.createPathWithRoundedCorners (9.0f), st.high.brighter (0.10f), st.edge);
            }
            raise (g, round ({ 350, 214 - (float) kHeader }, 140.0f), st.high.brighter (0.28f), st.low);
            recess (g, round ({ 350, 214 - (float) kHeader }, 129.0f), st.well);
            for (float a = -120.0f; a <= 120.1f; a += 10.0f) { g.setColour (st.lit.withAlpha (0.45f)); const auto c = Point (350, 170 - (float) kHeader); g.fillEllipse (Rect (1.8f, 1.8f).withCentre (polar (c, 74.0f, a))); }
            title ("Oscillator", 36, 80); title ("Filter Mod", 664, 80, Align::Right); title ("Volume", 664, 220, Align::Right);
            wave (Icon::Saw, 45, 148); wave (Icon::Square, 195, 148); text (g, "Mix", { 120, 192 - (float) kHeader }, 5.6f, st.ink, Face::VectorBold);
            well ({ 24, 436, 652, 64 });
            logo (44, 468, 25.0f, Align::Left);
            text (g, "Mono", { 128, 471 - (float) kHeader }, 10.0f, st.ink, Face::Heavy, Align::Left);
            for (int i = 0; i < 4; ++i)                                             // grade da caixa de baixo
            {
                g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (px (Rect (40, 374.0f - kHeader + 14.0f * (float) i, 620, 5)), 2.5f);
                g.setColour (juce::Colours::white.withAlpha (0.16f)); g.fillRect (px (Rect (42, 379.0f - kHeader + 14.0f * (float) i, 616, px.line (1.0f))));
            }
            break;
        }
        case Synth::RxP:
        {
            raise (g, rounded (at ({ 16, 58, 256, 256 }), 9.0f), st.high.brighter (0.12f), st.edge);
            raise (g, rounded (at ({ 280, 58, 222, 256 }), 9.0f), st.high.brighter (0.12f), st.edge);
            raise (g, rounded (at ({ 510, 58, 174, 256 }), 9.0f), st.high.brighter (0.12f), st.edge);
            well ({ 24, 104, 240, 202 }); well ({ 518, 104, 158, 202 });
            title ("Oscillators", 28, 71); title ("Filter", 292, 71); title ("Envelope", 522, 71);
            const Icon icons[] { Icon::Triangle, Icon::Saw, Icon::Square, Icon::Square, Icon::Square, Icon::RandomStep };
            for (int i = 0; i < 6; ++i) wave (icons[i], 42.0f + 40.4f * (float) i, 120, i > 2 && i < 5 ? 17.0f : 13.0f, 8);
            for (auto [r, caption] : { std::pair { Rect (16, 322, 188, 98), "Modulation" }, { Rect (212, 322, 214, 98), "Effects" }, { Rect (434, 322, 250, 98), "Output" } })
            {
                raise (g, rounded (at (r), 8.0f), st.high, st.edge.darker (0.2f));
                small (caption, r.getX() + 10.0f, r.getY() + 9.0f, Align::Left);
            }
            well ({ 24, 436, 652, 64 });
            logo (44, 468, 25.0f, Align::Left);
            text (g, "Poly", { 118, 471 - (float) kHeader }, 10.0f, st.ink, Face::Heavy, Align::Left);
            break;
        }
        case Synth::RxE:
        {
            juce::Path body;                                                        // a chapa curva, com tres mostradores
            body.startNewSubPath (20, 66 - (float) kHeader);
            body.quadraticTo (350, 40 - (float) kHeader, 680, 66 - (float) kHeader);
            body.lineTo (680, 318 - (float) kHeader);
            body.quadraticTo (350, 344 - (float) kHeader, 20, 318 - (float) kHeader);
            body.closeSubPath();
            raise (g, body.createPathWithRoundedCorners (12.0f), st.high.brighter (0.15f), st.edge);
            for (float x : { 128.0f, 350.0f, 572.0f }) { raise (g, round ({ x, 156 - (float) kHeader }, 82.0f), st.high.brighter (0.35f), st.low); recess (g, round ({ x, 156 - (float) kHeader }, 74.0f), st.well); }
            text (g, "Wave", { 128, 206 - (float) kHeader + 8.0f }, 6.4f, st.ink, Face::VectorBold);
            text (g, "Cutoff", { 350, 206 - (float) kHeader + 8.0f }, 6.4f, st.ink, Face::VectorBold);
            text (g, "Chorus / Ensemble", { 572, 98 - (float) kHeader }, 5.6f, st.ink, Face::VectorBold);
            for (const auto& [i, x] : { std::pair { Icon::Saw, 0.0f }, { Icon::Square, 1.0f / 6.0f }, { Icon::Pulse, 0.58f }, { Icon::ThinPulse, 1.0f } }) { const auto p = polar ({ 128, 156 }, 58.0f, -kSweep + 2 * kSweep * x); wave (i, p.x, p.y, 12, 7); }
            well ({ 20, 346, 660, 82 });
            title ("AR", 34, 387); title ("Output", 398, 387);
            well ({ 24, 436, 652, 64 });
            logo (44, 468, 25.0f, Align::Left);
            text (g, "Ensemble", { 118, 471 - (float) kHeader }, 10.0f, st.ink, Face::Heavy, Align::Left);
            break;
        }
        default:
        {
            well ({ 24, 52, 652, 46 });
            for (float x : { 104.0f, 596.0f }) { raise (g, round ({ x, 196 - (float) kHeader }, 74.0f), st.high.brighter (0.2f), st.low); recess (g, round ({ x, 196 - (float) kHeader }, 65.0f), st.well); }
            well ({ 20, 276, 168, 64 }, 9.0f); well ({ 512, 276, 168, 64 }, 9.0f);
            g.setColour (st.lit.withAlpha (0.8f));                                  // o caminho do sinal: modulador, FM, portadora
            for (float side : { -1.0f, 1.0f }) { const float x = 350.0f + side * 158.0f, y = 192.0f - kHeader; juce::Path a; a.addTriangle (x - 6.0f, y - 5.0f, x - 6.0f, y + 5.0f, x + 5.0f, y); g.fillPath (a); }
            juce::Path cap;                                                         // o cogumelo: chapeu com o envelope, pe com o LFO
            auto y = [] (float v) { return v - (float) kHeader; };
            cap.startNewSubPath (350, y (106)); cap.cubicTo (440, y (106), 506, y (152), 498, y (286));
            cap.quadraticTo (497, y (316), 462, y (318)); cap.lineTo (440, y (318)); cap.quadraticTo (422, y (320), 422, y (346)); cap.lineTo (430, y (428)); cap.lineTo (270, y (428)); cap.lineTo (278, y (346));
            cap.quadraticTo (278, y (320), 260, y (318)); cap.lineTo (238, y (318)); cap.quadraticTo (203, y (316), 202, y (286)); cap.cubicTo (194, y (152), 260, y (106), 350, y (106)); cap.closeSubPath();
            raise (g, cap, st.high.brighter (0.3f), st.edge);
            recess (g, rounded (at ({ 255, 140, 89, 108 }), 6.0f), st.well.interpolatedWith (st.low, 0.3f));
            title ("Modulator", 104, 109, Align::Centre); title ("Carrier", 596, 109, Align::Centre);
            title ("Modulation Env", 350, 122, Align::Centre); title ("LFO", 350, 354, Align::Centre);
            well ({ 20, 350, 226, 152 }); well ({ 454, 350, 226, 152 });
            title ("Global", 32, 366); title ("Volume Envelope", 466, 366);
            well ({ 254, 438, 192, 64 });
            logo (32, 480, 21.0f, Align::Left);
            text (g, "FM Synthesizer", { 108, 482 - (float) kHeader }, 6.4f, st.soft, Face::VectorBold, Align::Left);
            text (g, "Amount", { 412, 490 - (float) kHeader }, 5.2f, st.soft, Face::VectorBold);
            break;
        }
    }
    for (const auto& s : list) paintStill (g, s, st);
}

// ==================================================================== o que se move
void FacePanel::paintMoving (Graphics& g, const Spot& s, const Style& st)
{
    const Pixels px (g);
    const auto r = s.area;
    const float v = s.control != nullptr ? value (*s.control) : 0.0f;
    switch (s.kind)
    {
        case Kind::Knob:
        {
            const auto c = px (r.getCentre());
            const float radius = 0.5f * r.getWidth(), ring = radius + juce::jmax (4.0f, 0.14f * radius), a = -kSweep + 2.0f * kSweep * placeOf (*s.control, v), zero = -kSweep + 2.0f * kSweep * centreOf (*s.control);
            arc (g, c, ring, std::min (a, zero), std::max (a, zero), radius > 30.0f ? 6.0f : 4.6f, st.lit.withAlpha (0.16f), true);
            arc (g, c, ring, std::min (a, zero), std::max (a, zero), px.line (radius > 30.0f ? 2.6f : 2.0f), st.lit, true);
            const float w = juce::jmax (1.6f, 0.085f * radius);
            const auto from = polar (c, 0.34f * radius, a), to = polar (c, 0.90f * radius, a);
            g.setColour (juce::Colours::black.withAlpha (0.65f));
            g.drawLine ({ from, to }, w + 1.4f);
            g.setColour (juce::Colours::white.interpolatedWith (st.lit, 0.25f));
            g.drawLine ({ from, to }, w);
            if (s.caption.isEmpty() && s.control->reading == es3::Reading::Choice)               // o Sub mostra o que escolheu
                text (g, utf8 (s.control->text (v)), { r.getCentreX(), r.getBottom() + 13.0f }, 5.8f, st.lit, Face::VectorBold);
            break;
        }
        case Kind::Slider: case Kind::Fader:
        {
            const auto way = s.way;
            const float x = placeOf (*s.control, v), zero = centreOf (*s.control);
            if (s.kind == Kind::Fader)
            {
                glowBar (g, way.withX (way.getX() + way.getWidth() * std::min (x, zero)).withWidth (way.getWidth() * std::fabs (x - zero)).withSizeKeepingCentre (way.getWidth() * std::fabs (x - zero), 2.4f), st.lit);
                cap (g, Rect (12.0f, 18.0f).withCentre ({ way.getX() + way.getWidth() * x, way.getCentreY() }), st.knob, st.lit, false);
                break;
            }
            const float low = way.getBottom() - way.getHeight() * std::min (x, zero), high = way.getBottom() - way.getHeight() * std::max (x, zero);
            glowBar (g, { way.getCentreX() - 1.2f, high, 2.4f, low - high }, st.lit);
            cap (g, Rect (18.0f, 11.0f).withCentre ({ way.getCentreX(), way.getBottom() - way.getHeight() * x }), st.knob, st.lit, true);
            break;
        }
        case Kind::Span:
        {
            const auto way = s.way;
            const float a = way.getBottom() - way.getHeight() * placeOf (*s.control, v), b = way.getBottom() - way.getHeight() * placeOf (*s.second, value (*s.second));
            glowBar (g, { way.getCentreX() - 1.2f, std::min (a, b), 2.4f, std::fabs (a - b) }, st.lit);
            cap (g, { way.getCentreX() - 11.0f, a - 4.5f, 10.5f, 9.0f }, st.knob.darker (0.3f), st.ink, true);
            cap (g, { way.getCentreX() + 0.5f, b - 4.5f, 10.5f, 9.0f }, st.knob, st.lit, true);
            break;
        }
        case Kind::List: case Kind::Row:
            for (int i = 0; i < (int) s.control->choices.size(); ++i)
            {
                const auto k = keyArea (s, i);
                const bool on = i == juce::roundToInt (v - s.control->min);
                litKey (g, k, on, st.lit, st.edge);
                const auto letters = on ? Colour (0xff141210) : st.ink;
                if (s.pictures && i < (int) std::size (kLfoShapes)) icon (g, kLfoShapes[i], k.getCentre(), 13.0f, 6.0f, letters, 1.1f);
                else text (g, utf8 (s.control->choices[(size_t) i]) + (String (s.control->name) == "Octave" ? "'" : ""), k.getCentre(), 5.4f, letters, Face::VectorBold, Align::Centre, 0.0f, k.getWidth() - 5.0f);
            }
            break;
        case Kind::Screen:
            text (g, utf8 (s.control->text (v)), r.getCentre(), 7.0f, st.lit, Face::Lcd, Align::Centre, 0.0f, r.getWidth() - 4.0f);
            break;
        case Kind::Lamp:
            litKey (g, r, v > 0.5f, st.lit, st.edge);
            text (g, s.caption, r.getCentre(), 5.4f, v > 0.5f ? Colour (0xff141210) : st.ink, Face::VectorBold, Align::Centre, 0.0f, r.getWidth() - 5.0f);
            break;
        case Kind::Random:
        {
            const auto screen = r.withLeft (r.getRight() - 48.0f);
            litKey (g, r.withRight (r.getRight() - 52.0f), false, st.lit, st.edge.brighter (0.2f));
            text (g, s.caption, r.withRight (r.getRight() - 52.0f).getCentre(), 6.0f, st.ink, Face::VectorBold);
            recess (g, rounded (screen, 3.0f), Colour (0xff050807), 1.5f);
            text (g, String (juce::roundToInt (100.0f * amount)) + " %", screen.getCentre(), 7.0f, st.lit, Face::Lcd);
            break;
        }
        case Kind::Arc: break;
    }
    if (s.control != nullptr && isResonance (*s.control))                                         // embaixo do nome
        bandMark (g, { r.getCentreX(), r.getBottom() + (s.kind == Kind::Slider ? 20.0f : 24.0f) }, (es3::ResonanceBand) juce::roundToInt (patch[es3::P::Flt2Band]), st.lit, juce::Colours::black.withAlpha (0.5f));
}

void FacePanel::paintOverChildren (Graphics& g)
{
    if (! modern) { for (const auto& s : list) replicas::paintMoving (g, synth, s, patch, amount); return; }
    const auto st = style();
    for (const auto& s : list) paintMoving (g, s, st);
}

} // namespace ui
