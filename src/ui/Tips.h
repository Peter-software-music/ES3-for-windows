// A janelinha de ajuda que aparece quando o mouse fica parado sobre um controle, e os textos dela nas duas linguas.
#pragma once

#include "Theme.h"
#include "params/Parameters.h"

namespace ui
{

// O que esta sob o mouse: o numero de um parametro ou, para o que nao e parametro, um destes.
namespace tip
{
enum : int
{
    None = -1,
    Random = es3::kNumParams, RandomAmount, RandomGroup, ChainCuts, ChainOne, ChainTwo, Triangle, Square, EnvelopePoints, EnvelopeSustain, EnvelopeLoop, FixTiming,
    RouterPage, VectorPage, Brand,
    MacroStrip, MidiStrip, MacroOnly,
    PresetName, PresetArrows, Bypass, Compare, Copy, Paste, Undo, Redo, Advanced, SideChain, View,
    Quality, HqOffline, Skin, TopBar, Language, TipWindow, Animations, Wheel, KnobSpeed, Voices, Load, Panic, Presets, Digiwaves, OscWaves, SaveDefaults, FollowPreset, ChooseFace, Updates, Report
};
}

struct Tip { String title, body; };
Tip tipFor (int key);                              // titulo vazio: nada a explicar

class TipSource
{
public:
    virtual ~TipSource() = default;
    virtual int tipAt (Point panelPosition) const = 0;
    virtual Rect tipArea (Point) const { return {}; }          // a dica aparece logo abaixo; vazia: junto do mouse
};

// Lugar de uma janelinha: abaixo do controle e centrada nele; sem espaco embaixo, acima.
Rect beside (Rect control, float width, float height, Rect inside);

class TipView final : public juce::Component
{
public:
    TipView() { setInterceptsMouseClicks (false, false); setVisible (false); }
    void show (int key, const Tip&, Rect control, const String& value);
    void update (const String& value)   { if (value != current) { current = value; repaint(); } }
    int key() const                     { return isVisible() ? shown : (int) tip::None; }
    void paint (Graphics&) override;
private:
    static constexpr float kTextWidth = 206.0f;
    int shown = tip::None;
    Tip content;
    String current;
};

} // namespace ui
