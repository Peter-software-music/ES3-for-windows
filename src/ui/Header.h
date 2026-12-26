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

    // Os botoes a mais que aparecem com a UI de outro sintetizador em uso: voltar e editar com a UI do ES3. Quando foi o usuario
    // que escolheu a UI (Chosen), so o de voltar.
    enum class Extra { None, Shown, Editing, Chosen };

    void refresh (bool advancedOpen, Extra = Extra::None);                                   // chamada pelo relogio do painel
    void redraw() { backdrop.redraw(); repaint(); }                     // mudou a skin, a barra ou o idioma
    int tipAt (Point) const override;
    Rect tipArea (Point p) const override                               { const int b = buttonAt (p); return b >= 0 ? areaOf ((Button) b) : Rect(); }

    enum Button { Bypass, Previous, Next, Menu, Name, Compare, Copy, Paste, Undo, Redo, Side, View, Advanced, Back, Edit, kButtons };
    std::function<void (Button)> onExtra;                               // Back e Edit
    Rect areaOf (Button) const;                                         // vazia quando a barra em uso nao tem o botao
    void click (Button, int arrow = 0);                                 // arrow: 1 = seta de cima, -1 = seta de baixo (Side Chain e View)
    Rect arrowOf (Button, int arrow) const;

    void paintOverChildren (Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override                   { hover = -1; hoverArrow = 0; repaint(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    void paintBackdrop (Graphics&);
    void paintClassic (Graphics&);
    void paintModern (Graphics&);
    void arrows (Graphics&, Button, Colour, Colour over) const;
    String sideName() const;
    juce::PopupMenu::Options options (Rect) const;
    int buttonAt (Point) const;
    int arrowAt (Point) const;

    struct State
    {
        String name;
        Skin skin = Skin::Classic;
        bool modern = false, english = false, bypassed = false, side = false, advanced = false, edited = false, comparing = false, canPaste = false, canUndo = false, canRedo = false;
        int size = 100;
        Extra extra = Extra::None;
        bool operator== (const State&) const = default;
    };
    State now;
    bool canPaste = false;
    int hover = -1, hoverArrow = 0;
    // Mudar o tamanho da janela tira a seta de baixo do mouse. Cliques seguidos no mesmo ponto da tela continuam valendo.
    struct { Button button = View; int arrow = 0; Point where; juce::uint32 time = 0; } lastArrow;
    float wheel = 0.0f;
    Services& services;
    std::function<void()> toggleAdvanced;
    Backdrop backdrop { [this] (Graphics& g) { paintBackdrop (g); } };
};

} // namespace ui
