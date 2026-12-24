// As boas-vindas: aparecem uma vez depois de cada instalacao, por cima do painel inteiro, e deixam as primeiras escolhas a mao.
#pragma once

#include "Background.h"
#include "Controls.h"

namespace ui
{

class WelcomePage final : public juce::Component
{
public:
    enum class Next { Play, Presets, Help, Import };        // para onde ir ao fechar

    WelcomePage (Services&, std::function<void (Next)> whenClosed);

    void open();
    void redraw()                                           { backdrop.redraw(); repaint(); }       // mudou a skin ou o idioma

    struct Option
    {
        Rect area;
        std::function<String()> caption;
        std::function<bool()> lit;                          // vazio: um botao comum
        std::function<void()> action;
    };
    const std::vector<Option>& all() const                  { return options; }

    void resized() override                                 { backdrop.setBounds (getLocalBounds()); }
    void paintOverChildren (Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override       { if (hover != -1) { hover = -1; repaint(); } }
    bool keyPressed (const juce::KeyPress&) override;

private:
    void paintBackdrop (Graphics&);
    int optionAt (Point) const;

    Services& services;
    std::function<void (Next)> closed;
    std::vector<Option> options;
    int hover = -1;
    Backdrop backdrop { [this] (Graphics& g) { paintBackdrop (g); } };
};

} // namespace ui
