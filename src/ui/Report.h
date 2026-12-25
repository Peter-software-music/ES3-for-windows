// Relatar um problema: campos sobre o computador, que o usuario escreve ou pede para o ES3 preencher, e o relato. Enviar abre
// a pagina do projeto no GitHub com tudo isso em um texto so, e quem publica, com a propria conta, e o usuario.
#pragma once

#include "Background.h"
#include "Controls.h"

namespace ui
{

class ReportPage final : public juce::Component
{
public:
    enum Field { Machine, System, Version, Processor, Screen, Host, Audio, Program, kDetails, Title = kDetails, Story, kFields };
    enum Button { Fill, Send, Copy, Close, kButtons };

    ReportPage (Services&, std::function<void()> whenClosed);
    ~ReportPage() override;

    void open();
    void redraw();                                          // mudou a skin ou o idioma
    void press (int button);
    juce::TextEditor& field (int i) const                   { return *fields[(size_t) i]; }
    String title() const;                                   // o resumo ou, sem ele, o comeco do relato
    String text() const;                                    // tudo o que vai para o GitHub
    bool complaining() const                                { return incomplete; }          // falta o relato

    void resized() override                                 { backdrop.setBounds (getLocalBounds()); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override       { if (hover != -1) { hover = -1; repaint(); } }
    void paintOverChildren (Graphics&) override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    void fill();
    void paintBackdrop (Graphics&);
    int buttonAt (Point) const;
    static String nameOf (int field);

    Services& services;
    std::function<void()> closed;
    std::array<std::unique_ptr<juce::TextEditor>, (size_t) kFields> fields;
    int hover = -1;
    bool incomplete = false;
    Backdrop backdrop { [this] (Graphics& g) { paintBackdrop (g); } };
};

} // namespace ui
