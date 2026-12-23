// A faixa de baixo, como no ES2: os nove macros e o volume ou, no outro botao, os controladores MIDI. "Macro only" deixa na
// janela so esta faixa e a barra superior.
#pragma once

#include "Background.h"
#include "Controls.h"

namespace ui
{

constexpr int kStripTop = 483, kStripHeight = kHeight - kStripTop;

struct MacroSpot { int param; const char* name; };
inline constexpr MacroSpot kMacroSpots[] {
    { es3::P::MacroDetune, "Detune" }, { es3::P::MacroWave, "Wave" },   { es3::P::MacroCutoff, "Cutoff" },   { es3::P::MacroReso, "Reso" },
    { es3::P::MacroMod, "Mod" },       { es3::P::MacroAttack, "Atk" },  { es3::P::MacroDecay, "Dec" },       { es3::P::MacroSustain, "Sus" },
    { es3::P::MacroRelease, "Rel" },   { es3::P::Volume, "Vol" }
};
RingKnob macroKnob (int spot);                                          // os macros partem do centro; o volume, do minimo

// A chapa com os nomes, os aros dos botoes e os visores.
class StripPlate final : public StillLayer
{
public:
    StripPlate();
    void show (bool macrosInUse) { if (macros != macrosInUse) { macros = macrosInUse; redraw(); } }
private:
    void render (Graphics&) override;
    bool macros = true;
};

// Macro, MIDI e Macro only
class StripButtons final : public Control
{
public:
    explicit StripButtons (Services&);
    void mouseDown (const juce::MouseEvent&) override;
    int tipAt (Point) const override;
    Rect tipArea (Point) const override;
    void refresh() override;
protected:
    void draw (Graphics&) override;
private:
    int state() const { const auto s = services.processor.uiState(); return (s.midiStrip ? 1 : 0) + (s.macroOnly ? 2 : 0); }
    int seen;
};

} // namespace ui
