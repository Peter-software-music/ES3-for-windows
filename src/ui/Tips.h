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
    PresetName, PresetArrows, Bypass, Compare, Copy, Paste, Advanced, SideChain, View,
    Quality, HqOffline, Skin, TopBar, Language, TipWindow, Animations, Wheel, KnobSpeed, Voices, Load, Panic, Presets, Digiwaves
};
}

struct Tip { String title, body; };
Tip tipFor (int key);                              // titulo vazio: nada a explicar

class TipSource
{
public:
    virtual ~TipSource() = default;
    virtual int tipAt (Point panelPosition) const = 0;
};

class TipView final : public juce::Component
{
public:
    TipView() { setInterceptsMouseClicks (false, false); setVisible (false); }
    void show (int key, const Tip&, Point mouse, const String& value);
    int key() const { return isVisible() ? shown : (int) tip::None; }
    void paint (Graphics&) override;
private:
    static constexpr float kTextWidth = 206.0f;
    int shown = tip::None;
    Tip content;
    String current;
};

} // namespace ui
