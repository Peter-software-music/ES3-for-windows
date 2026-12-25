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
HelpTopic changes();                                        // o que mudou em cada versao, a mais nova primeiro (Changes.cpp)

// Um texto do manual que rola, com a barra ao lado
class HelpSheet final : public juce::Component
{
public:
    HelpSheet (Rect text, Rect bar, float namesWidth, std::function<void()> whenPressed);
    float show (const HelpTopic*);                          // devolve a altura total; o texto precisa continuar existindo
    void scrollBy (float dy)                                { scrollTo (offset + dy); }
    bool scrollKey (const juce::KeyPress&);                 // setas e Page Up / Down

    void paint (Graphics&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override         { dragging = false; repaint(); }

private:
    void scrollTo (float y);
    float getHeightF() const                                { return (float) getHeight(); }
    Rect track() const                                      { return { bar.getX() - area.getX(), 0.0f, bar.getWidth(), getHeightF() }; }
    Rect thumb() const;
    float layout (Graphics*) const;                         // mede (vazio) ou desenha. Devolve a altura total
    bool visible (const Graphics* g, float y, float h) const { return g != nullptr && y + h > offset - 14.0f && y < offset + area.getHeight() + 14.0f; }

    const Rect area, bar;
    const float names;
    std::function<void()> pressed;
    const HelpTopic* topic = nullptr;
    float offset = 0.0f, length = 0.0f, grabbed = 0.0f;
    bool dragging = false;
};

class HelpPage final : public juce::Component
{
public:
    explicit HelpPage (std::function<void()> whenClosed);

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
    Rect topicArea (int) const;
    int buttonAt (Point) const;                             // -1 = nada; -2 = Fechar
    void paintBackdrop (Graphics&);

    std::function<void()> closed;
    std::vector<HelpTopic> list;
    int current = 0, hover = -1;
    float length = 0.0f;
    Backdrop backdrop { [this] (Graphics& g) { paintBackdrop (g); } };
    HelpSheet sheet;
};

} // namespace ui
