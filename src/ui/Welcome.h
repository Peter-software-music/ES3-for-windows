// As boas-vindas: aparecem uma vez depois de cada instalacao e a cada versao nova, por cima do painel inteiro, e deixam as primeiras escolhas a
// mao. Quem ja usava o ES3 encontra a lista do que mudou; quem chegou agora, os primeiros passos. Um botao troca uma tela pela outra.
#pragma once

#include <optional>

#include "Controls.h"
#include "Help.h"

namespace ui
{

class WelcomePage final : public juce::Component
{
public:
    enum class Next { Play, Presets, Help, Import };        // para onde ir ao fechar
    enum class View { Steps, Changes };

    WelcomePage (Services&, std::function<void (Next)> whenClosed);

    void open (View);
    void show (View);
    void redraw();                                          // mudou a skin ou o idioma
    View view() const                                       { return current; }
    const HelpTopic& news() const                           { return list; }

    struct Option
    {
        Rect area;
        std::function<String()> caption;
        std::function<bool()> lit;                          // vazio: um botao comum
        std::function<void()> action;
        std::optional<View> only {};                        // vazio: aparece nas duas telas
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
    void paintSteps (Graphics&);
    void paintChanges (Graphics&);
    int optionAt (Point) const;
    bool here (const Option& o) const                       { return ! o.only || *o.only == current; }

    Services& services;
    std::function<void (Next)> closed;
    std::vector<Option> options;
    int hover = -1;
    View current = View::Steps;
    HelpTopic list;                                         // o que mudou em cada versao
    Backdrop backdrop { [this] (Graphics& g) { paintBackdrop (g); } };
    HelpSheet sheet;
};

} // namespace ui
