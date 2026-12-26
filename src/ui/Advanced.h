// Pagina "Avancado": qualidade do som, aparencia, UI, mouse e pastas. So ha opcoes que mudam alguma coisa de verdade.
#pragma once

#include "Background.h"
#include "Controls.h"

namespace ui
{

class AdvancedPage final : public ParamControl
{
public:
    explicit AdvancedPage (Services&);

    void refresh() override;
    void redraw() { waveRevision = -1; backdrop.redraw(); repaint(); }       // mudou a skin, o idioma ou um ajuste
    int tipAt (Point) const override;
    Rect tipArea (Point) const override;

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void paintOverChildren (Graphics& g) override                   { drawOptions (g); }

    // Cada opcao da pagina, na ordem em que aparece. Os testes automaticos percorrem todas.
    struct Option
    {
        int tipKey;
        Rect area;                                                  // o botao, ou a luz com o nome ao lado
        bool isLight;                                               // luz de ligar e desligar
        std::function<String()> caption;
        std::function<bool()> lit;                                  // vazio: botao comum
        std::function<void()> action;
        std::function<bool()> enabled {};                           // vazio: sempre
        std::function<bool()> locked {};                            // com um cadeado: o clique explica como liberar
        std::function<bool()> shown {};                             // vazio: sempre
        bool visible() const { return ! shown || shown(); }
    };
    const std::vector<Option>& all() const { return options; }

protected:
    void draw (Graphics&) override {}
    int paramAt (Point) const override;
    Point direction() const override                                { return dragging == es3::P::Aliasing ? Point (1.0f, 0.0f) : Point (0.0f, -1.0f); }
    float travel (int p) const override;
    Rect menuArea (int p) const override;

private:
    void drawBackdrop (Graphics&);
    void drawOptions (Graphics&);
    String defaultsText() const;
    bool es2Waves() const                                           { return seen.basic > 0 && services.prefs.waves == Settings::Waves::Es2; }
    template <typename E> void choice (int tipKey, Rect area, std::function<String()> caption, E Settings::Values::* field, E value);
    void light (int tipKey, Point, std::function<String()> caption, bool Settings::Values::* field);
    void chooseFace (es3::Synth);
    void button (int tipKey, Rect area, std::function<String()> caption, std::function<void()> action);

    std::vector<Option> options;
    Backdrop backdrop { [this] (Graphics& g) { drawBackdrop (g); } };
    struct Seen { int voices = 0, size = 0, presets = 0, waves = 0, rate = 0, load = 0; int basic = 0; bool es2 = false; es3::Quality quality = es3::Quality::Default;
                  es3::Synth face = es3::Synth::Es3; bool fits = true; bool operator== (const Seen&) const = default; } seen;
    int waveRevision = -1;
};

} // namespace ui
