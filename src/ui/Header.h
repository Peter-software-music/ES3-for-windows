// Barra superior, em duas versoes do mesmo tamanho: a classica, de metal, e a moderna, escura como a do Logic atual.
#pragma once

#include "Background.h"
#include "Controls.h"

namespace ui
{

class Header final : public juce::Component,
                     public TipSource
{
public:
    Header (Services&, std::function<void()> onAdvanced);

    void refresh (bool advancedOpen);                                   // chamada pelo relogio do painel
    void redraw() { backdrop.redraw(); repaint(); }                     // mudou a skin, a barra ou o idioma
    int tipAt (Point) const override;

    enum Button { Bypass, Previous, Next, Menu, Name, Compare, Copy, Paste, Side, View, Advanced, kButtons };
    Rect areaOf (Button) const;                                         // vazia quando a barra em uso nao tem o botao
    void click (Button);

    void paintOverChildren (Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override                   { hover = -1; repaint(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    void paintBackdrop (Graphics&);
    void paintClassic (Graphics&);
    void paintModern (Graphics&);
    juce::PopupMenu::Options options (Rect) const;
    int buttonAt (Point) const;

    struct State
    {
        String name;
        bool modern = false, dark = false, english = false, bypassed = false, side = false, advanced = false, edited = false, comparing = false, canPaste = false;
        int size = 100;
        bool operator== (const State&) const = default;
    };
    State now;
    bool canPaste = false;
    int hover = -1;
    float wheel = 0.0f;
    Services& services;
    std::function<void()> toggleAdvanced;
    Backdrop backdrop { [this] (Graphics& g) { paintBackdrop (g); } };
};

} // namespace ui
