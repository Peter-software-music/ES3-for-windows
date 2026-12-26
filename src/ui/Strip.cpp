#include "Strip.h"

#include "Layout.h"
#include "Modern.h"

namespace ui
{

namespace
{
const Rect kMacro { 6, 486, 27, 11 }, kMidi { 35, 486, 27, 11 }, kOnly { 6, 499, 56, 11 };
constexpr float kRow = 499.0f;                                          // o meio dos botoes giratorios
}

RingKnob macroKnob (int i) { return { { 171.5f + 54.5f * (float) i, kRow }, 9.5f, kMacroSpots[i].param == es3::P::Volume ? -135.0f : 0.0f }; }

// ==================================================================== chapa
StripPlate::StripPlate()
{
    setInterceptsMouseClicks (true, false);                             // em "Macro only", ela cobre o resto do painel
    setOpaque (true);
    setBounds (0, kStripTop, kWidth, kStripHeight);
}

void StripPlate::render (Graphics& g)
{
    stripMetal (g);
    const auto dark = ink (0xff10262f);
    auto name = [&] (const String& s, Point c, Align a = Align::Centre) { if (modernSkin()) modern::name (g, s, c, a); else text (g, s, c, 7.0f, dark, Face::Label, a); };
    if (macros)
    {
        if (modernSkin()) text (g, "CONTROLS", { 73.0f, kRow }, 6.2f, look().value, Face::Heavy, Align::Left);
        else text (g, "Controls", { 73.0f, kRow }, 7.6f, ink (0xff040c10), Face::Heavy, Align::Left);
        for (int i = 0; i < (int) std::size (kMacroSpots); ++i)
        {
            const auto k = macroKnob (i);
            ringKnobBody (g, k);
            for (float degrees : { -135.0f, 0.0f, 135.0f }) ringTick (g, k.centre, degrees, k.radius + 1.4f, k.radius + 3.6f);
            name (kMacroSpots[i].name, { k.centre.x - k.radius - 4.5f, kRow }, Align::Right);
        }
        return;
    }
    name ("MIDI Controller", { 73.0f, 492.0f }, Align::Left);
    name ("Assignments", { 73.0f, 504.0f }, Align::Left);
    for (int i = 0; i < es3::kNumCtrlSlots; ++i)
    {
        name ("Ctrl " + String::charToString ((juce::juce_wchar) ('A' + i)), { place::ctrl (i).getCentreX() - 5.0f, 492.0f });
        menuArrow (g, place::ctrlArrow (i));
        lcd (g, place::ctrl (i));
    }
}

// ==================================================================== botoes
StripButtons::StripButtons (Services& s) : Control (s, kMacro.getUnion (kOnly).expanded (1.0f)), seen (state()) {}

void StripButtons::refresh() { if (const int now = state(); now != seen) { seen = now; repaint(); } }

int StripButtons::tipAt (Point p) const
{
    return kMacro.contains (p) ? tip::MacroStrip : kMidi.contains (p) ? tip::MidiStrip : kOnly.contains (p) ? (int) tip::MacroOnly : (int) tip::None;
}

Rect StripButtons::tipArea (Point p) const { return kMacro.contains (p) ? kMacro : kMidi.contains (p) ? kMidi : kOnly; }

void StripButtons::mouseDown (const juce::MouseEvent& e)
{
    const auto p = at (e);
    auto s = services.processor.uiState();
    if (kMacro.contains (p))     s.midiStrip = false;
    else if (kMidi.contains (p)) s.midiStrip = true;
    else if (kOnly.contains (p)) { s.macroOnly = ! s.macroOnly; if (s.macroOnly) s.midiStrip = false; }
    else return;
    services.processor.setUiState (s);
    services.stripChanged();
    refresh();
}

void StripButtons::draw (Graphics& g)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    auto button = [&] (Rect area, const char* caption, bool lit)
    {
        const auto r = px (area);
        const float corner = 2.2f;
        if (modernSkin()) { modern::key (g, r, 2.6f, lit); text (g, String (caption).toUpperCase(), r.getCentre(), 5.4f, lit ? juce::Colours::white : modern::kSoft, Face::Small, Align::Centre, 0.0f, r.getWidth() - 3.0f); return; }
        g.setColour (metal (0xffe6eef0).withAlpha (0.55f));                              // luz na borda de baixo
        g.drawRoundedRectangle (r.reduced (0.5f * one).translated (0.0f, one), corner, one);
        if (lit)
        {
            g.setGradientFill (juce::ColourGradient (Colour (0xff25292b), 0, r.getY(), Colour (0xff434646), 0, r.getBottom(), false));
            g.fillRoundedRectangle (r, corner);
        }
        g.setColour (lit ? Colour (0xff14191b) : ink (0xff486069));
        g.drawRoundedRectangle (r.reduced (0.5f * one), corner, one);
        text (g, caption, r.getCentre(), 6.0f, lit ? look().value.brighter (0.12f) : ink (0xff2c4650), Face::Small, Align::Centre, 0.0f, r.getWidth() - 3.0f);
    };
    button (kMacro, "Macro", (seen & 1) == 0);
    button (kMidi, "MIDI", (seen & 1) != 0);
    button (kOnly, "Macro only", (seen & 2) != 0);
}

} // namespace ui
