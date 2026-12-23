// A pagina de ajuda: o manual do ES3 e os termos de uso, dentro do proprio painel. A explicacao de cada parametro e o mesmo
// texto da dica dele.
#pragma once

#include "Background.h"

namespace ui
{

struct HelpItem
{
    enum Kind { Heading, Text, Entry } kind;
    String title, body;                                     // Entry: nome a esquerda, explicacao a direita
};
struct HelpTopic { String title; std::vector<HelpItem> items; };
std::vector<HelpTopic> helpTopics();                        // no idioma em uso; o ultimo e o dos termos de uso

class HelpPage final : public juce::Component
{
public:
    explicit HelpPage (std::function<void()> whenClosed);
    ~HelpPage() override;

    void open (bool terms = false);
    void redraw();                                          // mudou a skin ou o idioma
    void choose (int topic);
    const std::vector<HelpTopic>& topics() const            { return list; }
    int topic() const                                       { return current; }
    float pageHeight() const                                { return length; }

    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override       { if (hover != -1) { hover = -1; repaint(); } }
    void paintOverChildren (Graphics&) override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    class Sheet;                                            // o texto, que rola
    Rect topicArea (int) const;
    int buttonAt (Point) const;                             // -1 = nada; -2 = Fechar
    void paintBackdrop (Graphics&);

    std::function<void()> closed;
    std::vector<HelpTopic> list;
    int current = 0, hover = -1;
    float length = 0.0f;
    Backdrop backdrop { [this] (Graphics& g) { paintBackdrop (g); } };
    std::unique_ptr<Sheet> sheet;
};

} // namespace ui
